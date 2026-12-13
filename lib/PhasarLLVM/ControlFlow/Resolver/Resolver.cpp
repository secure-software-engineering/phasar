/******************************************************************************
 * Copyright (c) 2017 Philipp Schubert.
 * All rights reserved. This program and the accompanying materials are made
 * available under the terms of LICENSE.txt.
 *
 * Contributors:
 *     Philipp Schubert and others
 *****************************************************************************/

/*
 * Resolver.cpp
 *
 *  Created on: 20.07.2018
 *      Author: nicolas bellec
 */

#include "phasar/PhasarLLVM/ControlFlow/Resolver/Resolver.h"

#include "phasar/ControlFlow/CallGraphAnalysisType.h"
#include "phasar/PhasarLLVM/ControlFlow/LLVMVFTableProvider.h"
#include "phasar/PhasarLLVM/ControlFlow/Resolver/CHAResolver.h"
#include "phasar/PhasarLLVM/ControlFlow/Resolver/NOResolver.h"
#include "phasar/PhasarLLVM/ControlFlow/Resolver/OTFResolver.h"
#include "phasar/PhasarLLVM/ControlFlow/Resolver/RTAResolver.h"
#include "phasar/PhasarLLVM/ControlFlow/Resolver/VTAResolver.h"
#include "phasar/PhasarLLVM/DB/LLVMProjectIRDB.h"
#include "phasar/PhasarLLVM/TypeHierarchy/DIBasedTypeHierarchy.h"
#include "phasar/PhasarLLVM/Utils/LLVMIRToSrc.h"
#include "phasar/PhasarLLVM/Utils/LLVMShorthands.h"
#include "phasar/Utils/Logger.h"

#include "llvm/ADT/STLExtras.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/Config/llvm-config.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DebugInfo.h"
#include "llvm/IR/DebugInfoMetadata.h"
#if LLVM_VERSION_MAJOR > 18
#include "llvm/IR/DebugProgramInstruction.h"
#endif
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/InstrTypes.h"
#include "llvm/IR/Instruction.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/IntrinsicInst.h"
#include "llvm/IR/Operator.h"
#include "llvm/Support/Casting.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/raw_ostream.h"

#include <memory>
#include <optional>
#include <tuple>

using namespace psr;

static const llvm::DIType *
getReceiverTypeInContext(const llvm::Value *Receiver,
                         const llvm::CallBase *CallSite) {
  // Inlining can describe one SSA value as both a class pointer and void*.
  // Match the variable to the call's inline context before consulting the
  // context-free helper, whose first debug user can belong to another call.
  llvm::SmallVector<const llvm::DILocalVariable *, 4> Variables;
  for (const auto *Context = CallSite->getDebugLoc().get(); Context;
       Context = Context->getInlinedAt()) {
    Variables.clear();
    const auto Consider = [&](const auto *Dbg) {
      const auto &Location = Dbg->getDebugLoc();
      if (!Location || !Dbg->getExpression()->getElements().empty() ||
          Dbg->getNumVariableLocationOps() != 1 ||
          Dbg->getVariableLocationOp(0) != Receiver ||
          Location->getInlinedAt() != Context->getInlinedAt() ||
          Location->getScope()->getSubprogram() !=
              Context->getScope()->getSubprogram()) {
        return;
      }
      Variables.push_back(Dbg->getVariable());
    };
#if LLVM_VERSION_MAJOR > 18
    if (auto *Metadata = llvm::ValueAsMetadata::getIfExists(
            const_cast<llvm::Value *>(Receiver))) { // NOLINT
      for (const auto *Record : Metadata->getAllDbgVariableRecordUsers()) {
        if (Record->isDbgValue()) {
          Consider(Record);
        }
      }
    }
#else
    llvm::SmallVector<llvm::DbgVariableIntrinsic *, 4> DebugUsers;
    llvm::findDbgUsers(DebugUsers,
                       const_cast<llvm::Value *>(Receiver)); // NOLINT
    for (const auto *Dbg : DebugUsers) {
      if (llvm::isa<llvm::DbgValueInst>(Dbg)) {
        Consider(Dbg);
      }
    }
#endif
    const llvm::DIType *Result = nullptr;
    for (const auto *Variable : Variables) {
      const auto *Type = stripPointerTypes(Variable->getType());
      if (!llvm::isa_and_nonnull<llvm::DICompositeType>(Type)) {
        continue;
      }
      if (Result && Result != Type) {
        return nullptr;
      }
      Result = Type;
    }
    if (Result) {
      return Result;
    }
  }
  return nullptr;
}

const llvm::DIType *psr::getReceiverType(const llvm::CallBase *CallSite) {
  if (!CallSite || CallSite->arg_empty() ||
      (CallSite->hasStructRetAttr() && CallSite->arg_size() < 2)) {
    return nullptr;
  }

  const auto *Receiver =
      CallSite->getArgOperand(unsigned(CallSite->hasStructRetAttr()));

  if (!Receiver->getType()->isPointerTy()) {
    return nullptr;
  }

  if (const auto *Type = getReceiverTypeInContext(Receiver, CallSite)) {
    return Type;
  }

  if (const auto *DITy = getVarTypeFromIR(Receiver)) {
    return stripPointerTypes(DITy);
  }

  if (const auto *Var =
          getDILocalVariable(Receiver->stripPointerCastsAndAliases())) {
    return stripPointerTypes(Var->getType());
  }

  return nullptr;
}

const llvm::Function *psr::getNonPureVirtualVFTEntry(
    const llvm::DIType *T, unsigned Idx, const llvm::CallBase *CallSite,
    const LLVMVFTableProvider &VTP, const llvm::DIType *ReceiverType) {
  auto VTIndex = *VTP.getVTableIndexInHierarchy(T, ReceiverType).begin();

  if (const auto *VT = VTP.getVFTableOrNull(T, VTIndex)) {
    const auto *Target = VT->getFunction(Idx);
    if (Target &&
        Target->getName() != DIBasedTypeHierarchy::PureVirtualCallName &&
        isConsistentCall(CallSite, Target)) {
      return Target;
    }
  }

  return nullptr;
}

std::string psr::getReceiverTypeName(const llvm::CallBase *CallSite) {
  const auto *RT = getReceiverType(CallSite);
  if (RT) {
    return RT->getName().str();
  }
  return "";
}

bool psr::isVirtualCall(const llvm::Instruction *Inst,
                        const LLVMVFTableProvider &VTP) {
  assert(Inst != nullptr);
  const auto *CallSite = llvm::dyn_cast<llvm::CallBase>(Inst);
  if (!CallSite) {
    return false;
  }
  // check potential receiver type
  const auto *RecType = getReceiverType(CallSite);
  if (!RecType) {
    return false;
  }

  if (!VTP.hasVFTable(RecType)) {
    return false;
  }
  auto Idx = getVFTIndex(CallSite);
  return Idx >= 0;
}

// Derived from LLVM's llvm::Function::hasAddressTaken()
static bool isAddressTakenImpl(const llvm::Value *F) {
  if (!F) {
    return false;
  }

  for (const auto &Use : F->uses()) {
    const auto *User = Use.getUser();

    if (llvm::isa<llvm::GlobalAlias>(User)) {
      if (isAddressTakenImpl(User)) {
        return true;
      }

      continue;
    }

    if (const auto *Glob = llvm::dyn_cast<llvm::GlobalVariable>(User)) {
      if (Glob->getName() == "llvm.compiler.used" ||
          Glob->getName() == "llvm.used") {
        continue;
      }

      return true;
    }

    const auto *Call = llvm::dyn_cast<llvm::CallBase>(User);
    if (!Call) {
      return true;
    }

    if (Call->isDebugOrPseudoInst()) {
      continue;
    }

    const auto *Intrinsic = llvm::dyn_cast<llvm::IntrinsicInst>(Call);
    if (Intrinsic && Intrinsic->isAssumeLikeIntrinsic()) {
      continue;
    }

    if (Call->isCallee(&Use)) {
      continue;
    }

    return true;
  }

  return false;
}

bool psr::isAddressTakenFunction(const llvm::Function *F) {
  return isAddressTakenImpl(F);
}

Resolver::Resolver(const LLVMProjectIRDB *IRDB, const LLVMVFTableProvider *VTP)
    : IRDB(IRDB), VTP(VTP) {
  assert(IRDB != nullptr);
}

void Resolver::handlePossibleTargets(const llvm::CallBase *CallSite,
                                     FunctionSetTy &PossibleTargets) {}

auto Resolver::resolveIndirectCall(const llvm::CallBase *CallSite)
    -> FunctionSetTy {
  FunctionSetTy PossibleTargets;
  if (VTP && isVirtualCall(CallSite, *VTP)) {
    resolveVirtualCall(PossibleTargets, CallSite);
  } else {
    // Note: Don't use resolveFunctionPointer() as fallback when
    // resolveVirtualCall() does not find callees, because this will break the
    // fixpoint computation when using the OTFResolver. Resolvers should install
    // a meaningful fallback themselves, if necessary.
    resolveFunctionPointer(PossibleTargets, CallSite);
  }

  return PossibleTargets;
}

llvm::ArrayRef<const llvm::Function *> Resolver::getAddressTakenFunctions() {
  if (!AddressTakenFunctions) {
    auto &ATF = AddressTakenFunctions.emplace();
    // XXX: Find better heuristic
    ATF.reserve(IRDB->getNumFunctions() / 2);
    for (const auto *F : IRDB->getAllFunctions()) {
      if (isAddressTakenFunction(F)) {
        ATF.push_back(F);
      }
    }
  }

  return *AddressTakenFunctions;
}

void Resolver::resolveFunctionPointer(FunctionSetTy &PossibleTargets,
                                      const llvm::CallBase *CallSite) {
  // we may wish to optimise this function
  // naive implementation that considers every function whose signature
  // matches the call-site's signature as a callee target
  PHASAR_LOG_LEVEL(DEBUG,
                   "Call function pointer: " << llvmIRToString(CallSite));

  for (const auto *F : getAddressTakenFunctions()) {
    if (isConsistentCall(CallSite, F)) {
      PossibleTargets.insert(F);
    }
  }
}

std::unique_ptr<Resolver>
Resolver::create(CallGraphAnalysisType Ty, const LLVMProjectIRDB *IRDB,
                 const LLVMVFTableProvider *VTP, const DIBasedTypeHierarchy *TH,
                 LLVMAliasInfoRef PT, BaseResolverProvider GetBaseRes) {
  assert(IRDB != nullptr);
  assert(VTP != nullptr);

  switch (Ty) {
  case CallGraphAnalysisType::NORESOLVE:
    return std::make_unique<NOResolver>(IRDB, VTP);
  case CallGraphAnalysisType::CHA:
    assert(TH != nullptr);
    return std::make_unique<CHAResolver>(IRDB, VTP, TH);
  case CallGraphAnalysisType::RTA:
    assert(TH != nullptr);
    return std::make_unique<RTAResolver>(IRDB, VTP, TH);
  case CallGraphAnalysisType::VTA: {
    assert(PT);
    auto BaseRes = [&]() -> MaybeUniquePtr<Resolver> {
      if (!GetBaseRes) {
        return std::make_unique<RTAResolver>(IRDB, VTP, TH);
      }

      return GetBaseRes(IRDB, VTP, TH, PT);
    }();
    assert(BaseRes != nullptr);
    return std::make_unique<VTAResolver>(IRDB, VTP, PT, std::move(BaseRes));
  }
  case CallGraphAnalysisType::OTF:
    assert(PT);
    return std::make_unique<OTFResolver>(IRDB, VTP, PT);
  case CallGraphAnalysisType::Invalid:
    llvm::report_fatal_error("Invalid callgraph algorithm specified");
  }

  llvm_unreachable("All possible callgraph algorithms should be handled in the "
                   "above switch");
}
