////////////////////////////////////////////////////////////////////////////////////
//                                                                                //
// Part of PCIT-CPP, under the Apache License v2.0 with LLVM and PCIT exceptions. //
// You may not use this file except in compliance with the License.               //
// See `https://github.com/PCIT-Project/PCIT-CPP/blob/main/LICENSE`for info.      //
//                                                                                //
////////////////////////////////////////////////////////////////////////////////////


#pragma once

#include <Evo.hpp>

#include "../source/source_data.hpp"
#include "../../include/type_ids.hpp"
#include "../../include/sema/Stmt.hpp"
#include "../../include/sema/Expr.hpp"
#include "../../include/warnings.hpp"

namespace pcit::panther{
	class Context;
}



namespace pcit::panther::sema{

	struct ReturnParamAccessorLifetimeStateID{
		ReturnParamID id;
		uint32_t index;

		[[nodiscard]] auto operator==(const ReturnParamAccessorLifetimeStateID&) const -> bool = default;
	};

	struct SpecialMemberThisAccessorLifetimeStateID{ // this.[MEMBER] in overload operator [delete] and [move]
		uint32_t abiIndex;

		[[nodiscard]] auto operator==(const SpecialMemberThisAccessorLifetimeStateID&) const -> bool = default;
	};

	struct UninitPtrLocalVar{
		VarID varID;

		[[nodiscard]] auto operator==(const UninitPtrLocalVar&) const -> bool = default;
	};

}


namespace std{

	template<>
	struct hash<pcit::panther::sema::ReturnParamAccessorLifetimeStateID>{
		auto operator()(pcit::panther::sema::ReturnParamAccessorLifetimeStateID id) const noexcept -> size_t {
			return evo::hashCombine(
				std::hash<pcit::panther::sema::ReturnParamID>{}(id.id), std::hash<uint32_t>{}(id.index)
			);
		};
	};

	template<>
	struct hash<pcit::panther::sema::SpecialMemberThisAccessorLifetimeStateID>{
		auto operator()(pcit::panther::sema::SpecialMemberThisAccessorLifetimeStateID id) const noexcept -> size_t {
			return std::hash<uint32_t>{}(id.abiIndex);
		};
	};

	template<>
	struct hash<pcit::panther::sema::UninitPtrLocalVar>{
		auto operator()(pcit::panther::sema::UninitPtrLocalVar local_var) const noexcept -> size_t {
			return std::hash<pcit::panther::sema::VarID>{}(local_var.varID);
		};
	};

}



namespace pcit::panther::sema{

	
	class ScopeLevel{
		public:
			struct ID : public core::UniqueID<uint32_t, struct ID> {
				using core::UniqueID<uint32_t, ID>::UniqueID;
			};



			struct ModuleInfo{
				SourceID sourceID;
				Token::ID tokenID;
				std::optional<EncapsulatingSymbolID> parent;
				bool isPrivate;
			};

			struct CFamilyModuleInfo{
				CFamilySourceID cFamilySourceID;
				Token::ID tokenID;
				std::optional<EncapsulatingSymbolID> parent;
				bool isPrivate;
			};

			struct TemplateTypeParamFlag{};
			struct TemplateTypeParam{
				TypeInfoVoidableID typeID;
				Token::ID location;
			};

			struct TemplateExprParamFlag{};
			struct TemplateExprParam{
				TypeInfoID typeID;
				sema::Expr value;
				Token::ID location;	
			};

			struct DeducedTypeFlag{};
			struct DeducedType{
				TypeInfoVoidableID typeID;
				Token::ID location;
			};

			struct DeducedExprFlag{};
			struct DeducedExpr{
				TypeInfoID typeID;
				sema::Expr value;
				Token::ID location;
			};

			struct MemberVarFlag{};
			struct MemberVar{
				Token::ID location;
			};

			struct UnionFieldFlag{};
			struct UnionField{
				Token::ID location;
				uint32_t field_index;
			};

			using Overload = evo::Variant<sema::FuncID, sema::TemplatedFuncID>;
			using OverloadList = evo::SmallVector<Overload>;

			struct FuncOverloadList{
				OverloadList funcs;
			};

			struct MethodOverloadFlag{};
			struct MethodOverloadList{
				OverloadList funcs;
			};

			struct ExtractedVariadicParam{
				ParamID param_id;
				TypeInfoID type_id;
				bool is_mut;
			};


			struct ForUnrollIndexFlag{};
			struct ForUnrollIndex{
				TypeInfoID typeID;
				sema::Expr value;
				Token::ID location;
			};


			using IdentID = evo::Variant<
				FuncOverloadList,
				MethodOverloadList,
				sema::FuncAliasID,
				sema::VarID,
				sema::GlobalVarID,
				sema::ParamID,
				sema::VariadicParamID,
				ExtractedVariadicParam,
				sema::ReturnParamID,
				sema::ErrorReturnParamID,
				sema::BlockExprOutputID,
				sema::ExceptParamID,
				sema::ForParamID,
				sema::OptCondUnwrapID,
				ModuleInfo,
				CFamilyModuleInfo,
				BaseType::AliasID,
				BaseType::DistinctAliasID,
				BaseType::AliasTemplateID,
				BaseType::StructID,
				BaseType::UnionID,
				BaseType::EnumID,
				BaseType::InterfaceID,
				sema::TemplatedStructID,
				sema::StructAliasTemplateID,
				sema::DeletedTypeID,
				TemplateTypeParam,
				TemplateExprParam,
				DeducedType,
				DeducedExpr,
				MemberVar,
				UnionField,
				ForUnrollIndex
			>;

			using NoLabelNode = std::monostate;
			using LabelNode = evo::Variant<
				NoLabelNode, sema::BlockExprID, sema::WhileID, sema::ForID, sema::ForUnrollID
			>;

			using LifetimeStateID = evo::Variant<
				sema::VarID,
				sema::ParamID,
				sema::ReturnParamID,
				sema::ErrorReturnParamID,
				sema::BlockExprOutputID,
				sema::ExceptParamID,
				sema::ForParamID,
				sema::OptCondUnwrapID,
				ReturnParamAccessorLifetimeStateID,
				SpecialMemberThisAccessorLifetimeStateID,
				UninitPtrLocalVar
			>;
			enum class LifetimeState{
				UNINIT,
				UNINIT_WITH_DEFAULT,
				INIT,
				INITIALIZING,
				MOVED_FROM,
			};

			struct LifetimeStateInfo{
				struct DeclInfo{
					std::optional<LifetimeState> potential_state_change = std::nullopt;
					unsigned num_sub_scopes = 0;
				};

				struct ModifyInfo{
					size_t scope_level_index;
					unsigned num_sub_scopes;

					[[nodiscard]] auto isPotential(size_t residing_scope_level_index) const -> bool {
						return residing_scope_level_index < this->scope_level_index;
					}
				};


				LifetimeState state;
				evo::Variant<DeclInfo, ModifyInfo> info;
			};


			struct ForUnrollLoopID{};
			using LoopMainScope = evo::Variant<sema::WhileID, sema::ForID, ForUnrollLoopID>;


		public:
			ScopeLevel(WarningContext _warn_context, sema::StmtBlock* stmt_block = nullptr) : 
				warn_context(_warn_context),
				_stmt_block(stmt_block),
				_label(std::nullopt),
				_label_node(NoLabelNode())
			{}

			ScopeLevel(WarningContext _warn_context, sema::StmtBlock& stmt_block) : 
				warn_context(_warn_context),
				_stmt_block(&stmt_block),
				_label(std::nullopt),
				_label_node(NoLabelNode())
			{}

			ScopeLevel(WarningContext _warn_context, sema::StmtBlock& stmt_block, Token::ID label, LabelNode label_node)
				: warn_context(_warn_context), _stmt_block(&stmt_block), _label(label), _label_node(label_node) {}


			~ScopeLevel() = default;

			[[nodiscard]] auto hasStmtBlock() const -> bool;
			[[nodiscard]] auto stmtBlock() const -> const sema::StmtBlock&;
			[[nodiscard]] auto stmtBlock()       ->       sema::StmtBlock&;

			[[nodiscard]] auto hasLabel() const -> bool { return this->_label.has_value(); };
			[[nodiscard]] auto getLabel() const -> Token::ID {
				evo::debugAssert(this->hasLabel(), "Doesn't have label");
				return *this->_label;
			}
			[[nodiscard]] auto getLabelNode() const -> const LabelNode& {
				evo::debugAssert(this->hasLabel(), "Doesn't have label node");
				return this->_label_node;
			}

			auto setIsDeferMainScope() -> void { this->is_defer_main_scope = true; }
			[[nodiscard]] auto isDeferMainScope() const -> bool { return this->is_defer_main_scope; }

			auto setIsLoopMainScope(LoopMainScope target_loop) -> void { this->loop_main_scope = target_loop; }
			[[nodiscard]] auto isLoopMainScope() const -> bool { return this->loop_main_scope.has_value(); }
			[[nodiscard]] auto getLoopMainScope() const -> LoopMainScope {
				evo::debugAssert(this->isLoopMainScope(), "Isn't loop main scope");
				return *this->loop_main_scope;
			}

			auto setDontDoShadowingChecks() -> void { this->do_shadowing_checks = false; }
			[[nodiscard]] auto doesShadowingChecks() const -> bool { return this->do_shadowing_checks; }

			auto setIsUnsafe() -> void { this->is_unsafe = true; }
			[[nodiscard]] auto isUnsafe() const -> bool { return this->is_unsafe; }


			auto addSubScope() -> void;
			auto setSubScopeTerminated() -> void;
			auto setSubScopeLabelTerminated() -> void;
			auto setSubScopeLoopTerminated() -> void;

			auto setFunctionTerminated() -> void;
			auto setLabelTerminated() -> void;
			auto setLoopTerminated() -> void;

			[[nodiscard]] auto isTerminated() const -> bool;
			[[nodiscard]] auto isFunctionTerminated() const -> bool;
			[[nodiscard]] auto isLabelTerminated() const -> bool;
			[[nodiscard]] auto isLoopTerminated() const -> bool;

			[[nodiscard]] auto allTerminatedSubScopesAreLabelTerminated() const -> bool;
			[[nodiscard]] auto anySubScopesAreLoopTerminated() const -> bool;

			[[nodiscard]] auto numUnterminatedSubScopes() const -> unsigned;

			auto resetSubScopes() -> void;



			using IsShadowRedef = bool;
			using AddIdentResult = evo::Expected<const IdentID*, IsShadowRedef>;

			[[nodiscard]] auto addIdent(std::string_view ident, sema::FuncID id, const class panther::Context& context)
				-> AddIdentResult;
			[[nodiscard]] auto addIdent(
				std::string_view ident, MethodOverloadFlag, sema::FuncID id, const class panther::Context& context
			) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::TemplatedFuncID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, MethodOverloadFlag, sema::TemplatedFuncID id)
				-> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::FuncAliasID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::VarID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::GlobalVarID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::ParamID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::VariadicParamID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, ExtractedVariadicParam id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::ReturnParamID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::ErrorReturnParamID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::BlockExprOutputID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::ExceptParamID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::ForParamID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::OptCondUnwrapID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(
				std::string_view ident,
				SourceID id,
				Token::ID location,
				std::optional<EncapsulatingSymbolID> parent,
				bool is_priv
			) -> AddIdentResult;
			[[nodiscard]] auto addIdent(
				std::string_view ident,
				CFamilySourceID id,
				Token::ID location,
				std::optional<EncapsulatingSymbolID> parent,
				bool is_priv
			) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, BaseType::AliasID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, BaseType::DistinctAliasID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, BaseType::AliasTemplateID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, BaseType::StructID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, BaseType::UnionID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, BaseType::EnumID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, BaseType::InterfaceID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::TemplatedStructID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::StructAliasTemplateID id) -> AddIdentResult;
			[[nodiscard]] auto addIdent(std::string_view ident, sema::DeletedTypeID id) -> AddIdentResult;


			//////////////////
			// addIdent overloads that require selector flags

			[[nodiscard]] auto addIdent(
				std::string_view ident, TemplateTypeParamFlag, TypeInfoVoidableID typeID, Token::ID location
			) -> AddIdentResult;

			[[nodiscard]] auto addIdent(
				std::string_view ident, TemplateExprParamFlag, TypeInfoID typeID, sema::Expr value, Token::ID location
			) -> AddIdentResult;

			[[nodiscard]] auto addIdent(
				std::string_view ident, DeducedTypeFlag, TypeInfoVoidableID typeID, Token::ID location
			) -> AddIdentResult;

			[[nodiscard]] auto addIdent(
				std::string_view ident, DeducedExprFlag, TypeInfoID typeID, sema::Expr value, Token::ID location
			) -> AddIdentResult;

			[[nodiscard]] auto addIdent(std::string_view ident, MemberVarFlag, Token::ID location) -> AddIdentResult;

			[[nodiscard]] auto addIdent(
				std::string_view ident, UnionFieldFlag, Token::ID location, uint32_t field_index
			) -> AddIdentResult;

			[[nodiscard]] auto addIdent(
				std::string_view ident, ForUnrollIndexFlag, TypeInfoID typeID, sema::Expr value, Token::ID location
			) -> AddIdentResult;



			// returns false if is a redefinition
			[[nodiscard]] auto disallowIdentForShadowing(std::string_view ident, const IdentID* id) -> bool;

			// returns nullptr if doesnt exist
			[[nodiscard]] auto lookupIdent(std::string_view ident) const -> const IdentID*;
			[[nodiscard]] auto lookupDisallowedIdentForShadowing(std::string_view ident) const -> const IdentID*;


			auto importIdentsFromAnotherScopeLevel(const ScopeLevel& other) -> void;


			[[nodiscard]] auto getIdents() const 
				-> evo::IterRange<std::unordered_map<std::string_view, IdentID>::const_iterator>;


			auto addIdentLifetimeState(LifetimeStateID lifetime_state_id, LifetimeState state) -> void;
			auto setIdentLifetimeState(
				LifetimeStateID lifetime_state_id, LifetimeState state, size_t this_scope_level_index
			) -> void;
			[[nodiscard]] auto setIdentLifetimeStateFromSubScope(
				LifetimeStateID lifetime_state_id, LifetimeState state, size_t scope_level_index_where_set
			) -> evo::Expected<void, LifetimeStateID>;
			[[nodiscard]] auto getIdentLifetimeState(
				LifetimeStateID lifetime_state_id, size_t this_scope_level_index
			) const -> std::optional<LifetimeState>;

			[[nodiscard]] auto getLifetimeStateInfos() const
				-> evo::IterRange<std::unordered_map<LifetimeStateID, LifetimeStateInfo>::const_iterator>;

			[[nodiscard]] auto getLifetimeStateInfos()
				-> evo::IterRange<std::unordered_map<LifetimeStateID, LifetimeStateInfo>::iterator>;


			auto addLifetimeStateOfValueInDefer(LifetimeStateID id, LifetimeState lifetime_state) -> void;

			struct LifetimeStateOfValueInDefer{
				LifetimeStateID id;
				LifetimeState lifetime_state;
			};
			[[nodiscard]] auto getLifetimeStateOfValuesInDefer() const -> evo::ArrayProxy<LifetimeStateOfValueInDefer>;


		public:
			WarningContext warn_context;

		private:
			[[nodiscard]] auto add_ident_default_impl(std::string_view ident, auto id) -> AddIdentResult;
	
		private:
			std::unordered_map<std::string_view, IdentID> ids{};
			std::unordered_map<std::string_view, const IdentID*> disallowed_idents_for_shadowing{};
			mutable evo::SpinLock idents_lock{};

			sema::StmtBlock* _stmt_block;
			std::optional<Token::ID> _label;
			LabelNode _label_node;
			std::optional<LoopMainScope> loop_main_scope = std::nullopt;
			bool is_defer_main_scope = false;
			bool do_shadowing_checks = true; // only for this level, doesn't affect sub-scopes or super-scopes
			bool is_unsafe = false;

			unsigned num_sub_scopes = 0;
			unsigned num_sub_scopes_terminated = 0;
			unsigned num_sub_scopes_label_terminated = 0;
			unsigned num_sub_scopes_loop_terminated = 0;
			mutable evo::SpinLock sub_scopes_and_stmt_block_lock{};


			std::unordered_map<LifetimeStateID, LifetimeStateInfo> lifetime_states{};
			mutable evo::SpinLock lifetime_states_lock{};

			evo::SmallVector<LifetimeStateOfValueInDefer, 4> lifetime_states_of_value_in_defer;

	};


}
