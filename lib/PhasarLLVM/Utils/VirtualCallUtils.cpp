#include "phasar/PhasarLLVM/Utils/VirtualCallUtils.h"

#include "llvm/ADT/STLExtras.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DataLayout.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Metadata.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Operator.h"

#include <limits>

using namespace psr;

bool psr::isVTablePointerLoad(const llvm::Value *V) {
  const auto *Load = llvm::dyn_cast<llvm::LoadInst>(V);
  if (!Load) {
    return false;
  }

  // A struct-path TBAA access tag is {base type, access type, offset}.
  const auto *Tag = Load->getMetadata(llvm::LLVMContext::MD_tbaa);
  if (!Tag || Tag->getNumOperands() < 2) {
    return false;
  }
  const auto *AccessTy = llvm::dyn_cast<llvm::MDNode>(Tag->getOperand(1));
  if (!AccessTy) {
    return false;
  }

  // The old TBAA format names the type in operand 0, the new one in operand 2.
  return llvm::any_of(AccessTy->operands(), [](const llvm::MDOperand &Op) {
    const auto *Name = llvm::dyn_cast<llvm::MDString>(Op);
    return Name && Name->getString() == "vtable pointer";
  });
}

std::optional<std::pair<const llvm::Value *, uint64_t>>
psr::getVFTIndexAndVT(const llvm::CallBase *CallSite) {
  const auto *Load =
      llvm::dyn_cast<llvm::LoadInst>(CallSite->getCalledOperand());
  if (Load == nullptr) {
    return std::nullopt;
  }

  const auto *SlotAddr = Load->getPointerOperand();
  const auto *GEP = llvm::dyn_cast<llvm::GetElementPtrInst>(SlotAddr);
  if (GEP == nullptr) {
    // Optimized code folds the zero-offset GEP of slot 0 away. Without the
    // vtable-pointer tag, this shape is just as well a call through the first
    // field of a C struct of function pointers.
    if (isVTablePointerLoad(SlotAddr)) {
      return {{SlotAddr, 0}};
    }
    return std::nullopt;
  }

  // Vtable GEPs index into a pointer array with a single index.
  // Multi-index GEPs (e.g. struct field access) are not vtable patterns.
  if (GEP->getNumOperands() != 2) {
    return std::nullopt;
  }

  const auto *Index = llvm::dyn_cast<llvm::ConstantInt>(GEP->getOperand(1));
  if (!Index || Index->isNegative()) {
    return std::nullopt;
  }

  const auto *VTable = GEP->getPointerOperand();
  const auto *ElementTy = GEP->getSourceElementType();
  if (ElementTy->isPointerTy()) {
    return {{VTable, Index->getZExtValue()}};
  }

  // Optimized code addresses the slot by its byte offset.
  if (ElementTy->isIntegerTy(8) && isVTablePointerLoad(VTable)) {
    const auto SlotSize = Load->getModule()
                              ->getDataLayout()
                              .getTypeStoreSize(Load->getType())
                              .getFixedValue();
    if (SlotSize != 0 && Index->getZExtValue() % SlotSize == 0) {
      return {{VTable, Index->getZExtValue() / SlotSize}};
    }
  }

  return std::nullopt;
}

std::optional<unsigned> psr::getVFTIndex(const llvm::CallBase *CallSite) {
  const auto IndexAndVT = getVFTIndexAndVT(CallSite);
  if (!IndexAndVT ||
      IndexAndVT->second > std::numeric_limits<unsigned>::max()) {
    return std::nullopt;
  }
  return unsigned(IndexAndVT->second);
}

bool psr::isVTableDispatch(const llvm::CallBase *CallSite) {
  const auto IndexAndVT = getVFTIndexAndVT(CallSite);
  return IndexAndVT && isVTablePointerLoad(IndexAndVT->first);
}

std::optional<std::tuple<const llvm::Value *, llvm::SmallVector<uint64_t, 3>,
                         llvm::Type *>>
psr::getConstGEPFieldAccess(const llvm::Value *PtrOperand) {
  const auto *GEP = llvm::dyn_cast<llvm::GEPOperator>(PtrOperand);
  if (!GEP || GEP->getNumOperands() < 3 || !GEP->hasAllConstantIndices()) {
    return std::nullopt;
  }
  llvm::SmallVector<uint64_t, 3> Indices;
  for (const llvm::Use &Idx : GEP->indices()) {
    Indices.push_back(llvm::cast<llvm::ConstantInt>(Idx.get())->getZExtValue());
  }
  return {{GEP->getPointerOperand(), std::move(Indices),
           GEP->getSourceElementType()}};
}

std::optional<std::tuple<const llvm::Value *, llvm::SmallVector<uint64_t, 3>,
                         llvm::Type *>>
psr::getStructVCallInfo(const llvm::CallBase *CallSite) {
  const auto *Load =
      llvm::dyn_cast<llvm::LoadInst>(CallSite->getCalledOperand());
  if (!Load) {
    return std::nullopt;
  }
  return getConstGEPFieldAccess(Load->getPointerOperand());
}

bool psr::isConsistentCall(const llvm::CallBase *CallSite,
                           const llvm::Function *DestFun) {
  if (CallSite->arg_size() < DestFun->arg_size()) {
    return false;
  }
  if (CallSite->arg_size() != DestFun->arg_size() && !DestFun->isVarArg()) {
    return false;
  }

  for (const auto &[Param, ArgOp] :
       llvm::zip_first(DestFun->args(), CallSite->args())) {

    const auto *ParamTy = Param.getType();
    const auto *ArgTy = ArgOp->getType();

    if (ParamTy == ArgTy) {
      // Trivial equality
      continue;
    }

    if (ParamTy->getTypeID() != ArgTy->getTypeID()) {
      // Trivial non-equality, e.g. PointerType and IntegerType
      return false;
    }

    if (ParamTy->isPointerTy()) {
      if (Param.hasByValAttr() !=
          CallSite->isByValArgument(ArgOp.getOperandNo())) {
        return false;
      }

      const auto *ParamSRetTy = Param.getParamStructRetType();
      const auto *ArgSRetTy =
          CallSite->getParamStructRetType(ArgOp.getOperandNo());
      if ((ParamSRetTy != nullptr) != (ArgSRetTy != nullptr)) {
        return false;
      }

      if (ParamSRetTy && ArgSRetTy) {
        // TODO: For better precision, compare the sret types as well
        // Trivial non-equality, e.g. PointerType and IntegerType
        if (ParamSRetTy->getTypeID() != ArgSRetTy->getTypeID()) {
          // Trivial non-equality, e.g. PointerType and IntegerType
          return false;
        }
      }
    }

    if (ParamTy->isStructTy()) {
      // Copied comment from struct-case in isTypeMatchForFunctionArgument():
      // > Well, we could do sanity checks here, but if the analysed code is
      // > insane we would miss callees, so we don't do that.

      continue;
    }

    // Types are non-equal and we could not find a reason to treat the same
    return false;
  }

  return true;
}
