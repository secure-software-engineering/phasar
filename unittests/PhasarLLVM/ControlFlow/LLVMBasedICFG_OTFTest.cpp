

#include "phasar/Config/Configuration.h"
#include "phasar/ControlFlow/CallGraphAnalysisType.h"
#include "phasar/PhasarLLVM/ControlFlow/LLVMBasedICFG.h"
#include "phasar/PhasarLLVM/ControlFlow/Resolver/Resolver.h"
#include "phasar/PhasarLLVM/DB/LLVMProjectIRDB.h"
#include "phasar/PhasarLLVM/HelperAnalyses.h"
#include "phasar/PhasarLLVM/HelperAnalysisConfig.h"
#include "phasar/PhasarLLVM/Pointer/LLVMAliasSet.h"
#include "phasar/PhasarLLVM/TypeHierarchy/DIBasedTypeHierarchy.h"
#include "phasar/PhasarLLVM/Utils/LLVMShorthands.h"
#include "phasar/PhasarLLVM/Utils/VirtualCallUtils.h"

#include "llvm/ADT/STLExtras.h"
#include "llvm/ADT/StringRef.h"
#include "llvm/IR/DebugInfoMetadata.h"
#include "llvm/IR/InstIterator.h"
#include "llvm/IR/Instruction.h"
#include "llvm/IR/Instructions.h"
#include "llvm/Support/raw_ostream.h"

#include "SrcCodeLocationEntry.h"
#include "TestConfig.h"
#include "gtest/gtest.h"

#include <optional>
#include <set>
#include <string>
#include <tuple>

using namespace psr;
using namespace psr::unittest;

static constexpr auto printCallees // NOLINT
    = [](auto &&Callees) {
        std::string Ret;
        llvm::raw_string_ostream OS(Ret);

        OS << "{ ";
        llvm::interleaveComma(
            llvm::map_range(
                Callees, [](const auto *Callee) { return Callee->getName(); }),
            OS);
        OS << " }";
        return Ret;
      };

TEST(LLVMBasedICFG_OTFTest, VirtualCallSite_7) {
  LLVMProjectIRDB IRDB(unittest::PathToLLTestFiles +
                       "call_graphs/virtual_call_7_cpp_dbg.ll");
  DIBasedTypeHierarchy TH(IRDB);
  LLVMAliasSet PT(&IRDB, false);
  LLVMBasedICFG ICFG(&IRDB, CallGraphAnalysisType::OTF, {"main"}, &TH, &PT);

  const llvm::Function *F = IRDB.getFunctionDefinition("main");
  const llvm::Function *VFuncA = IRDB.getFunctionDefinition("_ZN1A5VfuncEv");
  const llvm::Function *VFuncB = IRDB.getFunctionDefinition("_ZN1B5VfuncEv");

  ASSERT_TRUE(F);
  ASSERT_TRUE(VFuncA);
  ASSERT_TRUE(VFuncB);

  const auto *CallToAFunc = llvm::cast<llvm::Instruction>(testingLocInIR(
      LineColFunOp{19, 0, "main", llvm::Instruction::Call}, IRDB));
  ASSERT_TRUE(ICFG.isVirtualFunctionCall(CallToAFunc));
  const auto &AsCallees = ICFG.getCalleesOfCallAt(CallToAFunc);
  ASSERT_EQ(AsCallees.size(), 2U)
      << "Computed A's Callees: " << printCallees(AsCallees);
  ;
  ASSERT_TRUE(llvm::is_contained(AsCallees, VFuncA));
  ASSERT_TRUE(llvm::is_contained(ICFG.getCallersOf(VFuncA), CallToAFunc));

  const auto *CallToBFunc = llvm::cast<llvm::Instruction>(testingLocInIR(
      LineColFunOp{20, 0, "main", llvm::Instruction::Call}, IRDB));
  ASSERT_TRUE(ICFG.isVirtualFunctionCall(CallToBFunc));
  const auto &BsCallees = ICFG.getCalleesOfCallAt(CallToBFunc);
  ASSERT_EQ(BsCallees.size(), 2U)
      << "Computed B's Callees: " << printCallees(BsCallees);

  ASSERT_TRUE(llvm::is_contained(BsCallees, VFuncB));
  ASSERT_TRUE(llvm::is_contained(ICFG.getCallersOf(VFuncB), CallToBFunc));
}

// TEST(LLVMBasedICFG_OTFTest, VirtualCallSite_8) {
//   ProjectIRDB IRDB({pathToLLFiles + "call_graphs/virtual_call_8_cpp.ll"},
//                    IRDBOptions::WPA);
//   DIBasedTypeHierarchy TH(IRDB);
//   LLVMAliasInfo PT(IRDB);
//   LLVMBasedICFG ICFG(IRDB, CallGraphAnalysisType::OTF, {"main"}, &TH, &PT);
//   const llvm::Function *F = IRDB.getFunctionDefinition("main");
//   const llvm::Function *FooC =
//   IRDB.getFunctionDefinition("_ZZ4mainEN1C3fooEv"); ASSERT_TRUE(F);
//   ASSERT_TRUE(FooC);

//   auto CS1 = getNthInstruction(F, 15);
//   auto CS2 = getNthInstruction(F, 21);

//   auto Callees1 = ICFG.getCalleesOfCallAt(CS1);
//   auto Callees2 = ICFG.getCalleesOfCallAt(CS2);

//   ASSERT_TRUE(Callees1.count(FooC));
//   ASSERT_TRUE(Callees2.count(FooC));
// }

TEST(LLVMBasedICFG_OTFTest, FunctionPtrCall_2) {
  LLVMProjectIRDB IRDB(unittest::PathToLLTestFiles +
                       "call_graphs/function_pointer_2_cpp_dbg.ll");
  DIBasedTypeHierarchy TH(IRDB);
  LLVMAliasSet PT(&IRDB, false);
  LLVMBasedICFG ICFG(&IRDB, CallGraphAnalysisType::OTF, {"main"}, &TH, &PT);

  const llvm::Function *Bar = IRDB.getFunctionDefinition("_Z3barv");

  const auto *FPtrCall = llvm::cast<llvm::Instruction>(testingLocInIR(
      LineColFunOp{8, 0, "main", llvm::Instruction::Call}, IRDB));
  const auto &Callees = ICFG.getCalleesOfCallAt(FPtrCall);

  ASSERT_EQ(Callees.size(), 1U)
      << "Too many callees: " << printCallees(Callees);
  ASSERT_EQ(llvm::is_contained(Callees, Bar), 1U);
}

TEST(LLVMBasedICFG_OTFTest, FunctionPtrCall_3) {
  LLVMProjectIRDB IRDB(unittest::PathToLLTestFiles +
                       "call_graphs/function_pointer_3_cpp_dbg.ll");
  DIBasedTypeHierarchy TH(IRDB);
  LLVMAliasSet PT(&IRDB, false);
  LLVMBasedICFG ICFG(&IRDB, CallGraphAnalysisType::OTF, {"main"}, &TH, &PT);

  const llvm::Function *Foo = IRDB.getFunctionDefinition("_Z3foov");

  const auto *FPtrCall = llvm::cast<llvm::Instruction>(testingLocInIR(
      LineColFunOp{10, 0, "main", llvm::Instruction::Call}, IRDB));

  const auto &Callees = ICFG.getCalleesOfCallAt(FPtrCall);

  ASSERT_EQ(Callees.size(), 1U)
      << "Computed  Callees: " << printCallees(Callees);
  ASSERT_EQ(llvm::is_contained(Callees, Foo), 1U);
}

TEST(LLVMBasedICFG_OTFTest,
     KeepsTypedReceiverWhenAnotherInlineContextErasesThePointer) {
  LLVMProjectIRDB IRDB(unittest::PathToLLTestFiles +
                       "call_graphs/virtual_receiver_context_o2_cpp_dbg.ll");
  const auto *Destroy = IRDB.getFunctionDefinition("destroy_target");
  ASSERT_NE(Destroy, nullptr);

  size_t Calls = 0;
  for (const auto &Inst : llvm::instructions(Destroy)) {
    const auto *Call = llvm::dyn_cast<llvm::CallBase>(&Inst);
    if (!Call || !Call->isIndirectCall()) {
      continue;
    }
    ++Calls;

    // The same pointer is also described as void* by an inlined helper.
    const auto *Type = getReceiverType(Call);
    ASSERT_NE(Type, nullptr);
    EXPECT_EQ(Type->getName(), "Target");
    const auto *Namespace = llvm::dyn_cast<llvm::DINamespace>(Type->getScope());
    ASSERT_NE(Namespace, nullptr);
    EXPECT_EQ(Namespace->getName(), "api");
  }
  EXPECT_EQ(Calls, 1U);
}

static const llvm::CallBase *getOnlyIndirectCall(const LLVMProjectIRDB &IRDB,
                                                 llvm::StringRef FunName) {
  const auto *Fun = IRDB.getFunctionDefinition(FunName);
  if (!Fun) {
    ADD_FAILURE() << "No definition of " << FunName.str();
    return nullptr;
  }

  const llvm::CallBase *Result = nullptr;
  for (const auto &Inst : llvm::instructions(Fun)) {
    const auto *Call = llvm::dyn_cast<llvm::CallBase>(&Inst);
    if (!Call || !Call->isIndirectCall()) {
      continue;
    }
    if (Result) {
      ADD_FAILURE() << "More than one indirect call in " << FunName.str();
      return nullptr;
    }
    Result = Call;
  }

  if (!Result) {
    ADD_FAILURE() << "No indirect call in " << FunName.str();
  }
  return Result;
}

static std::set<std::string> getCalleeNames(const LLVMBasedICFG &ICFG,
                                            const llvm::CallBase *Call) {
  std::set<std::string> Names;
  for (const auto *Callee : ICFG.getCalleesOfCallAt(Call)) {
    Names.insert(Callee->getName().str());
  }
  return Names;
}

TEST(LLVMBasedICFG_OTFTest, ExcludesUnrelatedDestructorTargets) {
  HelperAnalyses HA(unittest::PathToLLTestFiles +
                        "call_graphs/virtual_receiver_context_o2_cpp_dbg.ll",
                    {"main"},
                    {
                        .PTATy = AliasAnalysisType::UnionFind,
                        .CGTy = CallGraphAnalysisType::OTF,
                        .AutoGlobalSupport = false,
                        .AllowLazyPTS = false,
                    });

  // The destructor call loads slot 0 of the vtable without a GEP. It must
  // only reach the complete destructors of api::Target and its subclass,
  // never the identically shaped classes in namespace unrelated, nor any other
  // vtable entry.
  const auto *Call = getOnlyIndirectCall(HA.getProjectIRDB(), "destroy_target");
  ASSERT_NE(Call, nullptr);
  EXPECT_EQ(getVFTIndex(Call), 0U);

  // D1 is an alias of D2, so the vtables contain D2.
  const std::set<std::string> Expected = {
      "_ZN3api6TargetD2Ev",
      "_ZN3api12_GLOBAL__N_15LocalD2Ev",
  };
  EXPECT_EQ(getCalleeNames(HA.getICFG(), Call), Expected);
}

namespace {
/// (with debug info, alias analysis backing the OTF resolver)
using OptimizedCallParam = std::tuple<bool, AliasAnalysisType>;

class OptimizedCallTest : public ::testing::TestWithParam<OptimizedCallParam> {
protected:
  /// \p Base is the .ll file name without the `_dbg.ll` / `.ll` suffix.
  [[nodiscard]] static std::string getFile(llvm::StringRef Base) {
    return (unittest::PathToLLTestFiles + "call_graphs/" + Base +
            (std::get<0>(GetParam()) ? "_dbg.ll" : ".ll"))
        .str();
  }

  [[nodiscard]] static HelperAnalysisConfig getConfig() {
    return {
        .PTATy = std::get<1>(GetParam()),
        .CGTy = CallGraphAnalysisType::OTF,
        .AutoGlobalSupport = false,
    };
  }
};

using OptimizedVirtualCallTest = OptimizedCallTest;
using OptimizedOpsTableTest = OptimizedCallTest;
} // namespace

static std::string
printOptimizedCallParam(const ::testing::TestParamInfo<OptimizedCallParam> &I) {
  return (std::get<0>(I.param) ? "Dbg_" : "NoDbg_") +
         toString(std::get<1>(I.param));
}

// AndersenOTF computes its own call graph, but shares the vtable-slot
// detection. The intra-procedural CFLAnders alias sets cannot see the vtable
// stores of the optimized fixtures at all.
static auto getOptimizedCallParams() {
  return ::testing::Combine(::testing::Bool(),
                            ::testing::Values(AliasAnalysisType::UnionFind,
                                              AliasAnalysisType::AndersenOTF));
}

TEST_P(OptimizedVirtualCallTest, ResolvesFoldedSlotZero) {
  HelperAnalyses HA(getFile("optimized_virtual_call_1_cpp"), {"main"},
                    getConfig());

  const auto *Call =
      getOnlyIndirectCall(HA.getProjectIRDB(), "_Z8callAreaPK5Shape");
  ASSERT_NE(Call, nullptr);
  EXPECT_EQ(getVFTIndex(Call), 0U);

  const std::set<std::string> Expected = {
      "_ZNK6Circle4areaEv",
      "_ZNK6Square4areaEv",
  };
  EXPECT_EQ(getCalleeNames(HA.getICFG(), Call), Expected);
}

TEST_P(OptimizedVirtualCallTest, ResolvesByteOffsetSlot) {
  HelperAnalyses HA(getFile("optimized_virtual_call_1_cpp"), {"main"},
                    getConfig());

  const auto *Call =
      getOnlyIndirectCall(HA.getProjectIRDB(), "_Z6callIdPK5Shape");
  ASSERT_NE(Call, nullptr);
  EXPECT_EQ(getVFTIndex(Call), 2U);

  // Square inherits Shape::id().
  const std::set<std::string> Expected = {
      "_ZNK5Shape2idEv",
      "_ZNK6Circle2idEv",
  };
  EXPECT_EQ(getCalleeNames(HA.getICFG(), Call), Expected);
}

INSTANTIATE_TEST_SUITE_P(LLVMBasedICFG_OTFTest, OptimizedVirtualCallTest,
                         getOptimizedCallParams(), printOptimizedCallParam);

TEST_P(OptimizedOpsTableTest, KeepsFunctionPointerTargets) {
  HelperAnalyses HA(getFile("optimized_ops_table_1_c"), {"main"}, getConfig());

  // Same shape as an optimized virtual call, but there is no vtable. The
  // targets must survive; the analyses may add the other field's functions.
  const auto *OpenCall = getOnlyIndirectCall(HA.getProjectIRDB(), "callOpen");
  ASSERT_NE(OpenCall, nullptr);
  EXPECT_EQ(getVFTIndex(OpenCall), std::nullopt);
  const auto OpenCallees = getCalleeNames(HA.getICFG(), OpenCall);
  EXPECT_TRUE(OpenCallees.contains("fileOpen"));
  EXPECT_TRUE(OpenCallees.contains("sockOpen"));

  const auto *CloseCall = getOnlyIndirectCall(HA.getProjectIRDB(), "callClose");
  ASSERT_NE(CloseCall, nullptr);
  EXPECT_EQ(getVFTIndex(CloseCall), std::nullopt);
  const auto CloseCallees = getCalleeNames(HA.getICFG(), CloseCall);
  EXPECT_TRUE(CloseCallees.contains("fileClose"));
  EXPECT_TRUE(CloseCallees.contains("sockClose"));
}

INSTANTIATE_TEST_SUITE_P(LLVMBasedICFG_OTFTest, OptimizedOpsTableTest,
                         getOptimizedCallParams(), printOptimizedCallParam);

int main(int Argc, char **Argv) {
  ::testing::InitGoogleTest(&Argc, Argv);
  return RUN_ALL_TESTS();
}
