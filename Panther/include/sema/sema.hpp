////////////////////////////////////////////////////////////////////////////////////
//                                                                                //
// Part of PCIT-CPP, under the Apache License v2.0 with LLVM and PCIT exceptions. //
// You may not use this file except in compliance with the License.               //
// See `https://github.com/PCIT-Project/PCIT-CPP/blob/main/LICENSE`for info.      //
//                                                                                //
////////////////////////////////////////////////////////////////////////////////////


#pragma once


#include <Evo.hpp>
#include <PCIT_core.hpp>
#include <PIR.hpp>

#include "../AST/AST.hpp"
#include "../TypeManager.hpp"
#include "./sema_ids.hpp"
#include "./Stmt.hpp"
#include "./Expr.hpp"
#include "../../src/symbol_proc/symbol_proc_ids.hpp"
#include "../intrinsics.hpp"


namespace pcit::panther{
	class SymbolProc;
	class Context;
}


namespace pcit::panther::sema{

	struct Location{
		uint32_t line;
		uint32_t collumn;
	};



	struct IntValue{
		using ID = IntValueID;

		core::GenericInt value;
		std::optional<BaseType::ID> typeID; // nullopt if type is unknown (needs to be set before usage)
	};

	struct FloatValue{
		using ID = FloatValueID;

		core::GenericFloat value;
		std::optional<BaseType::ID> typeID; // nullopt if type is unknown (needs to be set before usage)
	};

	struct BoolValue{
		using ID = BoolValueID;

		bool value;
		bool isBool32;
	};

	struct StringValue{
		using ID = StringValueID;

		std::string value;
		bool isDataPtr;
	};

	struct AggregateValue{
		using ID = AggregateValueID;

		evo::SmallVector<Expr> values;
		BaseType::ID typeID;
		bool isComptime;
	};

	struct CharValue{
		using ID = CharValueID;

		char value;
	};

	struct RawPtrValue{
		using ID = RawPtrValueID;

		core::GenericInt value;
	};

	struct GlobalPtrOffset{
		using ID = GlobalPtrOffsetID;
		
		Expr base;
		size_t byteOffset;
	};
	


	struct TemplateIntrinsicFuncInstantiation{
		using ID = TemplateIntrinsicFuncInstantiationID;

		TemplateIntrinsicFunc::Kind kind;
		evo::SmallVector<evo::Variant<TypeInfo::ID, core::GenericValue>> templateArgs;
	};

	struct Copy{
		using ID = CopyID;

		Expr expr;
		TypeInfo::ID exprTypeID;
		bool isInitialization;
	};

	struct Move{
		using ID = MoveID;

		Expr expr;
		TypeInfo::ID exprTypeID;
		bool isInitialization;
	};

	struct Forward{
		using ID = ForwardID;

		Expr expr;
		TypeInfo::ID exprTypeID;
		bool isInitialization;
	};


	struct FuncPtr{
		using ID = FuncPtrID;

		FuncID targetFuncID;
	};

	namespace AddrOf{
		using ID = AddrOfID;
	}


	namespace Null{
		using ID = NullID;
	}

	namespace Uninit{
		using ID = UninitID;
	}

	namespace Zeroinit{
		using ID = ZeroinitID;
	}



	struct ConversionToOptional{
		using ID = ConversionToOptionalID;

		Expr expr;
		TypeInfo::ID targetTypeID;
	};


	struct OptionalNullCheck{
		using ID = OptionalNullCheckID;
		
		Expr expr;
		TypeInfo::ID targetTypeID;
		bool equal;
	};

	struct OptionalExtract{
		using ID = OptionalExtractID;
		
		Expr expr;
		TypeInfo::ID targetTypeID;
		Location location;
	};


	struct Deref{
		using ID = DerefID;

		Expr expr;
		TypeInfo::ID targetTypeID;
	};

	struct Unwrap{
		using ID = UnwrapID;

		Expr expr;
		TypeInfo::ID targetTypeID;
		Location location;
		bool isComptime;
	};


	struct OrElse{
		using ID = OrElseID;

		Expr lhs;
		Expr rhs;
		TypeInfo::ID lhsTypeID;
		Location location;
	};


	struct Accessor{
		using ID = AccessorID;

		Expr target;
		TypeInfo::ID targetTypeID;
		uint32_t memberABIIndex;
	};

	struct UnionAccessor{
		using ID = UnionAccessorID;

		Expr target;
		TypeInfo::ID targetTypeID;
		uint32_t fieldIndex;
		Location location;
	};


	struct LogicalAnd{
		using ID = LogicalAndID;

		Expr lhs;
		Expr rhs;
	};


	struct LogicalOr{
		using ID = LogicalOrID;

		Expr lhs;
		Expr rhs;
	};


	struct TryElseExpr{
		using ID = TryElseExprID;

		Expr attempt;
		StmtBlock elseBlock{};
		evo::SmallVector<ExceptParamID> exceptParams;
		Location location;
	};


	struct TryElseInterfaceExpr{
		using ID = TryElseInterfaceExprID;

		Expr attempt;
		StmtBlock elseBlock{};
		evo::SmallVector<ExceptParamID> exceptParams;
		Location location;
	};


	struct TryCatchExpr{
		using ID = TryCatchExprID;

		Expr attempt;
		Expr except;
		evo::SmallVector<ExceptParamID> exceptParams;
		Location location;
	};

	struct TryCatchInterfaceExpr{
		using ID = TryCatchInterfaceExprID;

		Expr attempt;
		Expr except;
		evo::SmallVector<ExceptParamID> exceptParams;
		Location location;
	};


	struct BlockExpr{
		using ID = BlockExprID;

		struct Output{
			TypeInfo::ID typeID;
			std::optional<Token::ID> ident;
		};

		Token::ID label;
		evo::SmallVector<Output> outputs;
		StmtBlock block;

		[[nodiscard]] auto hasNamedOutputs() const -> bool { return this->outputs[0].ident.has_value(); }
	};


	struct FakeTermInfo{
		using ID = FakeTermInfoID;

		enum class ValueCategory{
			EPHEMERAL,
			CONCRETE_CONST,
			CONCRETE_MUT,
			FORWARDABLE,
		};

		enum class LifetimeState{
			NOT_APPLICABLE,
			INIT,
			INITIALIZING,
			UNINIT,
			MOVED_FROM,
		};
		
		ValueCategory valueCategory;
		LifetimeState valueState;
		TypeInfo::ID typeID;
		Expr expr;
		bool isComptime;
		bool ableToBeComptime;
	};


	struct MakeInterfacePtr{
		using ID = MakeInterfacePtrID;

		Expr expr;
		BaseType::Interface::ID interfaceID;
		TypeInfo::ID implTypeID;
	};

	struct InterfacePtrExtractThis{
		using ID = InterfacePtrExtractThisID;

		Expr expr;
	};


	struct InterfaceCall{
		using ID = InterfaceCallID;

		Expr value;
		BaseType::Function::ID funcTypeID;
		BaseType::Interface::ID interfaceID;
		uint32_t vtableFuncIndex;
		evo::SmallVector<Expr> args;
	};


	struct InterfacePtrMemberAccessor{
		using ID = InterfacePtrMemberAccessorID;
		
		Expr value;
		BaseType::Interface::ID currentInterfaceID;
		size_t accessorIndex;
	};


	struct Indexer{
		using ID = IndexerID;

		Expr target;
		TypeInfo::ID targetTypeID;
		evo::SmallVector<Expr> indices;
		Location location;
	};


	struct DefaultNew{
		using ID = DefaultNewID;

		TypeInfo::ID targetTypeID;
		Location location;
		bool isInitialization;
		bool isForInParam;
	};


	struct InitArrayRef{
		using ID = InitArrayRefID;	

		Expr expr;
		BaseType::ArrayRef::ID targetTypeID;
		evo::SmallVector<evo::Variant<uint64_t, Expr>> dimensions;
	};

	struct ArrayRefIndexer{
		using ID = ArrayRefIndexerID;

		Expr target;
		BaseType::ArrayRef::ID targetTypeID;
		evo::SmallVector<Expr> indices;
		Location location;
	};


	struct ArrayRefSize{
		using ID = ArrayRefSizeID;

		Expr target;
		BaseType::ArrayRef::ID targetTypeID;
	};


	struct ArrayRefDimensions{
		using ID = ArrayRefDimensionsID;

		Expr target;
		BaseType::ArrayRef::ID targetTypeID;
	};

	struct ArrayRefData{
		using ID = ArrayRefDataID;

		Expr target;
		BaseType::ArrayRef::ID targetTypeID;
	};

	struct ArrayRefSubarray{
		using ID = ArrayRefSubarrayID;

		Expr target;
		BaseType::ArrayRef::ID targetTypeID;
		Expr offsetIndex;
		Expr numElements;
	};


	struct UnionDesignatedInitNew{
		using ID = UnionDesignatedInitNewID;

		Expr value;
		BaseType::Union::ID unionTypeID;
		uint32_t fieldIndex;
	};

	struct UnionTagCmp{
		using ID = UnionTagCmpID;

		Expr value;
		BaseType::Union::ID unionTypeID;
		uint32_t fieldIndex;
		bool isEqual;
	};


	struct SameTypeCmp{
		using ID = SameTypeCmpID;

		TypeInfo::ID typeID;
		Expr lhs;
		Expr rhs;
		bool isEqual;
	};



	//////////////////////////////////////////////////////////////////////
	// statements


	struct FuncCall{
		using ID = FuncCallID;

		struct FuncPtr{
			BaseType::Function::ID funcTypeID;
			sema::Expr funcPtr; 
		};
		using TargetType = evo::Variant<FuncID, IntrinsicFunc::Kind, TemplateIntrinsicFuncInstantiationID, FuncPtr>;

		TargetType target;
		evo::SmallVector<Expr> args;
		Location location;
	};


	struct TryElse{
		using ID = TryElseID;

		struct FuncPtr{
			BaseType::Function::ID funcTypeID;
			sema::Expr funcPtr; 
		};

		evo::Variant<FuncID, FuncPtr> target;
		evo::SmallVector<Expr> args;
		evo::SmallVector<ExceptParamID> exceptParams;
		StmtBlock elseBlock;
		Location location;
	};

	struct TryElseInterface{
		using ID = TryElseInterfaceID;

		Expr value;
		BaseType::Function::ID funcTypeID;
		BaseType::Interface::ID interfaceID;
		uint32_t vtableFuncIndex;
		evo::SmallVector<Expr> args;
		evo::SmallVector<ExceptParamID> exceptParams;
		StmtBlock elseBlock;
		Location location;
	};


	struct Asm{
		using ID = AsmID;

		struct Param{
			std::string_view name;
			TypeInfo::ID typeID;
			Expr value;
			std::string_view constraint;
			bool isMut;
		};

		struct RetParam{
			std::string_view name;
			TypeInfo::ID typeID;
			std::string_view constraint;
		};

		std::string_view code;
		evo::SmallVector<Param> params;
		evo::SmallVector<std::string_view> clobbers;
		evo::SmallVector<RetParam> retParams;
		bool isSideEffect;
		bool isAlignStack;
		Location location;
	};


	struct Assign{
		using ID = AssignID;

		std::optional<Expr> lhs; // nullopt if is a discard
		Expr rhs;
		Location location;
	};

	struct MultiAssign{
		using ID = MultiAssignID;

		evo::SmallVector<evo::Variant<Expr, TypeInfo::ID>> targets; // TypeInfo::ID if is a discard
		Expr value;
		Location location;
	};

	struct Return{
		using ID = ReturnID;

		std::optional<Expr> value; // nullopt means return void
		std::optional<Token::ID> targetLabel;
		evo::SmallVector<bool> errorReturnParamsToDelete; // Each index matches the return param, true means delete
		Location location;
	};

	struct Error{
		using ID = ErrorID;

		std::optional<Expr> value; // nullopt means return void
		evo::SmallVector<bool> returnParamsToDelete; // Each index matches the return param, true means delete
		Location location;
	};

	struct Unreachable{
		using ID = UnreachableID;
		
		std::optional<Expr> message;
		Location location;
	};

	struct Break{
		using ID = BreakID;

		std::optional<Token::ID> label;
	};

	struct Continue{
		using ID = ContinueID;

		std::optional<Token::ID> label;
	};

	struct Delete{
		using ID = DeleteID;

		Expr expr;
		TypeInfo::ID exprTypeID;
		Location location;
	};

	struct BlockScope{
		using ID = BlockScopeID;
		
		Token::ID openBrace;
		Token::ID closeBrace;
		StmtBlock block{};
	};

	struct Conditional{
		using ID = ConditionalID;

		struct OptUnwrapInfo{
			TypeInfo::ID conditionalTypeID;
			sema::OptCondUnwrapID optCondUnwrapID;	
		};

		Expr cond;
		std::optional<OptUnwrapInfo> optUnwrapInfo;
		Token::ID ifToken;
		std::optional<Token::ID> elseToken;
		Token::ID closeBraceToken;
		StmtBlock thenStmts{};
		StmtBlock elseStmts{};

		[[nodiscard]] auto isOptUnwrap() const -> bool { return this->optUnwrapInfo.has_value(); }
	};

	struct While{
		using ID = WhileID;

		enum class Kind{
			NORMAL,
			WHILE_TRUE_WITH_BREAK,
			WHILE_TRUE,
		};

		Expr cond;
		Token::ID whileToken;
		std::optional<Token::ID> label;
		StmtBlock block{};
		Kind kind;
	};

	struct For{
		using ID = ForID;

		struct Iterable{
			Expr expr;
			FuncID createIteratorFunc;
			const BaseType::Interface::Impl& iteratorImpl;
		};

		struct Param{
			Token::ID ident;
			TypeInfo::ID typeID;
			Expr expr;
		};
		
		evo::SmallVector<Iterable> iterables;
		Token::ID forToken;
		std::optional<Token::ID> label;
		evo::SmallVector<Param> params{};
		StmtBlock block{};
		std::optional<StmtBlock> elseBlock{};
	};

	struct ForUnroll{
		using ID = ForUnrollID;

		Token::ID forToken;
		std::optional<Token::ID> label;
		evo::SmallVector<StmtBlock> stmtBlocks{};
		bool hasElse;
	};


	struct Switch{
		using ID = SwitchID;

		struct Case{
			Token::ID token;
			evo::SmallVector<Expr> values{}; // empty if `else`
			StmtBlock stmtBlock{};

			[[nodiscard]] auto isElse() const -> bool { return this->values.empty(); }
		};

		enum class Kind{
			NO_JUMP,
			PARTIAL,
			COMPLETE,
		};

		Token::ID switchToken;
		TypeInfo::ID condTypeID;
		Expr cond;
		evo::SmallVector<Case> cases;
		Kind kind;
	};



	struct Defer{
		using ID = DeferID;

		Token::ID deferToken;
		bool isErrorDefer;
		StmtBlock block{};
	};

	

	struct OpDeleteThisAccessor{ uint32_t abiIndex;	};
	struct LifetimeStart{
		using ID = LifetimeStartID;

		evo::Variant<Expr, OpDeleteThisAccessor> target;
		TypeInfo::ID typeID;
	};

	struct LifetimeEnd{
		using ID = LifetimeEndID;

		evo::Variant<Expr, OpDeleteThisAccessor> target;
		TypeInfo::ID typeID;
	};



	struct UnusedExpr{
		using ID = UnusedExprID;
		
		Expr expr;
	};



	struct Param{
		using ID = ParamID;

		uint32_t index;
		uint32_t abiIndex;
	};

	struct VariadicParam{
		using ID = VariadicParamID;
		
		uint32_t startIndex;
		uint32_t startABIIndex;
		uint32_t numParams;
	};

	struct ReturnParam{
		using ID = ReturnParamID;

		uint32_t index;
		uint32_t abiIndex;
	};

	struct ErrorReturnParam{
		using ID = ErrorReturnParamID;

		uint32_t index;
		uint32_t abiIndex;
	};

	struct BlockExprOutput{
		using ID = BlockExprOutputID;

		uint32_t index;
		Token::ID label;
		Token::ID ident;
		TypeInfo::ID typeID;
	};


	struct ExceptParam{
		using ID = ExceptParamID;

		Token::ID ident;
		uint32_t index;
		TypeInfo::ID typeID;
	};


	struct ForParam{
		using ID = ForParamID;
		
		Token::ID ident;
		TypeInfo::ID typeID;
		bool isIndex;
		bool isMut;
	};

	struct OptCondUnwrap{
		using ID = OptCondUnwrapID;
		
		Token::ID ident;
		TypeInfo::ID typeID;
		bool isMut;
	};


	struct Var{
		using ID = VarID;

		AST::VarDef::Kind kind;
		Token::ID ident;
		Expr expr;
		std::optional<TypeInfo::ID> typeID; // is nullopt iff (kind == `def` && is fluid)
		Location location;
		bool isMovable;
	};



	struct GlobalVar{
		using ID = GlobalVarID;

		using DeletedInfo = std::optional<std::string_view>;

		AST::VarDef::Kind kind;
		evo::Variant<SourceID, CFamilySourceID, BuiltinModuleID> sourceID;
		evo::Variant<Token::ID, CFamilySourceDeclInfoID, BuiltinModuleStringID> ident;
		std::string cFamilyMangledName; // empty if not c-family type
		std::optional<EncapsulatingSymbolID> parent;
		evo::Variant<std::monostate, Expr, DeletedInfo> value; // is monostate if def not done, or if c-family type
		std::optional<TypeInfo::ID> typeID; // is nullopt iff (kind == `def` && is fluid)
		bool isPrivate;
		bool isExport;
		std::optional<SymbolProcID> symbolProcID;

		std::atomic<bool> defCompleted = false;
		std::optional<pir::GlobalVar::ID> comptimePIRGlobal{};

		[[nodiscard]] auto isCFamilyVar() const -> bool { return this->sourceID.is<CFamilySourceID>(); }
		[[nodiscard]] auto isBuiltinVar() const -> bool { return this->sourceID.is<BuiltinModuleID>(); }
		[[nodiscard]] auto getName(const class panther::SourceManager& source_manager) const -> std::string_view;
	};


	struct Func{
		using ID = FuncID;

		struct CompilerCreatedOpOverload{
			Token::ID parentName;
			Token::Kind overloadKind;
		};

		struct Param{
			evo::Variant<Token::ID, CFamilySourceDeclInfoID, BuiltinModuleStringID> ident;
			std::optional<Expr> defaultValue;
			bool defaultValueIsComptime;
			bool mustLabel;
		};

		enum class Status{
			NOT_DONE,
			INTERFACE_METHOD_NO_DEFAULT,
			SUSPENDED,
			DEF_DONE,
		};

		template<class ForceInit>
		struct AttributesImpl{
			bool isPrivate  = ForceInit(); // meaningless if not member
			bool isRTDiff   = ForceInit(); // meaningless if not both comptime and runtime
			bool isExport   = ForceInit(); // always true if is clang
			bool isImplicit = ForceInit(); // meaningless if not member
			bool isNaked    = ForceInit();
		};
		using Attributes = AttributesImpl<void>; // this trick forces all members to be initialized


		struct DefValue{
			sema::StmtBlock stmtBlock{};
			sema::StmtBlock stmtBlockRT{};
		};

		struct ExternValue{};

		struct DeleteValue{
			std::optional<sema::StringValueID> message;
		};

		using Value = evo::Variant<DefValue, ExternValue, DeleteValue>;
		using Name = evo::Variant<Token::ID, CFamilySourceDeclInfoID, CompilerCreatedOpOverload, BuiltinModuleStringID>;


		evo::Variant<SourceID, CFamilySourceID, BuiltinModuleID> sourceID;
		Name name;
		std::string cFamilyMangledName; // empty if not c-family
		std::optional<EncapsulatingSymbolID> parent;
		BaseType::Function::ID typeID;
		evo::SmallVector<Param> params;
		evo::SmallVector<Token::ID> returnParamIdents; // empty if not named
		evo::SmallVector<Token::ID> errorParamIdents;  // empty if not named
		std::optional<SymbolProcID> symbolProcID; // only value if is sema src and not auto-generated
		uint32_t minNumArgs;
		bool hasInParam;
		Attributes attributes;

		std::optional<sema::TemplatedFuncID> templated_func_id = std::nullopt;
		uint32_t instanceID = std::numeric_limits<uint32_t>::max(); // max if not an instantiation

		Value value{};

		std::atomic<Status> status = Status::NOT_DONE;


		[[nodiscard]] auto isSrcFunc() const -> bool { return this->sourceID.is<SourceID>(); }
		[[nodiscard]] auto isCFamilyFunc() const -> bool { return this->sourceID.is<CFamilySourceID>(); }
		[[nodiscard]] auto isBuiltinFunc() const -> bool { return this->sourceID.is<BuiltinModuleID>(); }
		
		[[nodiscard]] auto getName(const class panther::SourceManager& source_manager) const -> std::string_view;
		[[nodiscard]] auto getParamName(
			const Param& param, const class panther::SourceManager& source_manager
		) const -> std::string_view;

		[[nodiscard]] auto isEquivalentOverload(const Func& rhs, const class panther::Context& context) const -> bool;

		[[nodiscard]] auto isMethod(const class panther::Context& context) const -> bool;

		[[nodiscard]] auto hasNamedReturns() const -> bool { return this->returnParamIdents.empty() == false; }
		[[nodiscard]] auto hasNamedErrors() const -> bool { return this->errorParamIdents.empty() == false; }

		[[nodiscard]] auto isDef() const -> bool { return this->value.is<DefValue>(); }
		[[nodiscard]] auto isExtern() const -> bool { return this->value.is<ExternValue>(); }
		[[nodiscard]] auto isDeleted() const -> bool { return this->value.is<DeleteValue>(); }
	};



	struct FuncAlias{
		using ID = FuncAliasID;

		SourceID sourceID;
		Token::ID ident;
		std::optional<EncapsulatingSymbolID> parent;
		evo::SmallVector<evo::Variant<sema::FuncID, sema::TemplatedFuncID>> aliasedOverloads;
		bool isPrivate;
	};




	struct TemplatedFunc{
		using ID = TemplatedFuncID;
		using NonDeducerVariadicArg = std::monostate;
		using Arg = evo::Variant<TypeInfo::VoidableID, core::GenericValue, NonDeducerVariadicArg>;

		struct Instantiation{
			struct ErroredReasonParamDeductionFailed{
				size_t arg_index;
			};

			struct ErroredReasonArgTypeMismatch{
				size_t arg_index;
				TypeInfo::ID expected_type_id;
				TypeInfo::ID got_type_id;
			};

			struct ErroredReasonTypeDoesntImplInterface{
				size_t arg_index;
				TypeInfo::ID interface_type_id;
				TypeInfo::ID got_type_id;
			};

			struct ErroredReasonErroredAfterDecl{};

			using ErroredReason = evo::Variant<
				std::monostate, // not errored
				ErroredReasonParamDeductionFailed,
				ErroredReasonArgTypeMismatch,
				ErroredReasonTypeDoesntImplInterface,
				ErroredReasonErroredAfterDecl
			>;

			std::atomic<std::optional<SymbolProcID>> symbolProcID{}; // nullopt means its being generated
			std::optional<Func::ID> funcID{}; // nullopt means it's being worked on

			ErroredReason errored_reason = std::monostate();

			[[nodiscard]] auto errored() const -> bool { return this->errored_reason.is<std::monostate>() == false; }

			Instantiation() = default;
			Instantiation(const Instantiation&) = delete;
			Instantiation(Instantiation&&) = delete;
		};

		struct TemplateParam{
			std::optional<TypeInfo::ID> typeID;
			evo::Variant<std::monostate, Expr, TypeInfo::VoidableID> defaultValue;
		};

		SymbolProc& symbolProc;
		size_t minNumTemplateArgs;
		evo::SmallVector<TemplateParam> templateParams;
		evo::SmallVector<bool> paramIsDeducer;
		bool isVariadic;

		struct InstantiationInfo{
			Instantiation& instantiation;
			std::optional<uint32_t> instantiationID; // only has value if it needs to be compiled

			[[nodiscard]] auto needsToBeCompiled() const -> bool { return this->instantiationID.has_value(); }
		};
		[[nodiscard]] auto createOrLookupInstantiation(evo::SmallVector<Arg>&& args) -> InstantiationInfo;

		[[nodiscard]] auto getInstantiationArgs(uint32_t instantiation_id) const -> evo::SmallVector<Arg>;

		[[nodiscard]] auto hasAnyDefaultParams() const -> bool {
			return this->minNumTemplateArgs != this->templateParams.size();
		}

		[[nodiscard]] auto isMethod(const class panther::Context& context) const -> bool;


		TemplatedFunc(
			SymbolProc& symbol_proc,
			size_t min_num_template_args,
			evo::SmallVector<TemplateParam>&& template_params,
			evo::SmallVector<bool>&& param_is_deducer,
			bool is_variadic
		) : 
			symbolProc(symbol_proc), 
			minNumTemplateArgs(min_num_template_args),
			templateParams(std::move(template_params)),
			paramIsDeducer(std::move(param_is_deducer)),
			isVariadic(is_variadic)
		{}

		private:
			core::LinearStepAlloc<Instantiation, size_t> instantiations{};
			std::unordered_map<evo::SmallVector<Arg>, Instantiation&> instantiation_map{};
			mutable evo::SpinLock instantiation_lock{};
	};


	struct TemplatedStruct{
		using ID = TemplatedStructID;

		BaseType::StructTemplate::ID templateID;
		SymbolProc& symbolProc;
	};


	struct AliasOfTemplate{
		using ID = AliasOfTemplateID;

		SourceID sourceID;
		Token::ID ident;
		std::optional<EncapsulatingSymbolID> parent;
		evo::Variant<TemplatedStruct::ID, ID, BaseType::AliasTemplate::ID> aliasedID;
		bool requiresPub;
		bool isDistinct;
		bool isPrivate;
	};


	struct DeletedType{
		using ID = DeletedTypeID;

		SourceID sourceID;
		Token::ID ident;
		std::optional<Expr> message;
	};

}
