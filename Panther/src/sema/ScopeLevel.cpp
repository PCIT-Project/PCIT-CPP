////////////////////////////////////////////////////////////////////////////////////
//                                                                                //
// Part of PCIT-CPP, under the Apache License v2.0 with LLVM and PCIT exceptions. //
// You may not use this file except in compliance with the License.               //
// See `https://github.com/PCIT-Project/PCIT-CPP/blob/main/LICENSE`for info.      //
//                                                                                //
////////////////////////////////////////////////////////////////////////////////////


#include "./ScopeLevel.hpp"

#include "../../include/Context.hpp"


namespace pcit::panther::sema{


	auto ScopeLevel::hasStmtBlock() const -> bool {
		return this->_stmt_block != nullptr;
	}

	auto ScopeLevel::stmtBlock() const -> const sema::StmtBlock& {
		evo::debugAssert(this->_stmt_block != nullptr, "this scope doesn't have a stmt block");

		return *this->_stmt_block;
	}

	auto ScopeLevel::stmtBlock() -> sema::StmtBlock& {
		evo::debugAssert(this->_stmt_block != nullptr, "this scope doesn't have a stmt block");

		return *this->_stmt_block;
	}



	auto ScopeLevel::addSubScope() -> void {
		const auto lock = std::scoped_lock(this->sub_scopes_and_stmt_block_lock);

		this->num_sub_scopes += 1;
	}

	auto ScopeLevel::setSubScopeTerminated() -> void {
		const auto lock = std::scoped_lock(this->sub_scopes_and_stmt_block_lock);

		evo::debugAssert(
			this->num_sub_scopes != this->num_sub_scopes_terminated, "setSubScopeTerminated called too many times"
		);

		this->num_sub_scopes_terminated += 1;
	}

	auto ScopeLevel::setSubScopeLabelTerminated() -> void {
		const auto lock = std::scoped_lock(this->sub_scopes_and_stmt_block_lock);

		evo::debugAssert(
			this->num_sub_scopes_terminated >= this->num_sub_scopes_label_terminated,
			"Cannot have more label-terminated sub-scopes than terminated sub-scopes"
		);

		this->num_sub_scopes_label_terminated += 1;
	}

	auto ScopeLevel::setSubScopeLoopTerminated() -> void {
		const auto lock = std::scoped_lock(this->sub_scopes_and_stmt_block_lock);

		evo::debugAssert(
			this->num_sub_scopes_terminated >= this->num_sub_scopes_loop_terminated,
			"Cannot have more loop-terminated sub-scopes than terminated sub-scopes"
		);

		this->num_sub_scopes_loop_terminated += 1;
	}


	auto ScopeLevel::setFunctionTerminated() -> void {
		const auto lock = std::scoped_lock(this->sub_scopes_and_stmt_block_lock);
		this->_stmt_block->setFunctionTerminated();
	}

	auto ScopeLevel::setLabelTerminated() -> void {
		const auto lock = std::scoped_lock(this->sub_scopes_and_stmt_block_lock);
		this->_stmt_block->setLabelTerminated();
	}

	auto ScopeLevel::setLoopTerminated() -> void {
		const auto lock = std::scoped_lock(this->sub_scopes_and_stmt_block_lock);
		this->_stmt_block->setLoopTerminated();
	}

	auto ScopeLevel::isTerminated() const -> bool {
		const auto lock = std::scoped_lock(this->sub_scopes_and_stmt_block_lock);
		
		return (this->hasStmtBlock() && this->stmtBlock().isTerminated())
			|| (this->num_sub_scopes > 0 && this->num_sub_scopes == this->num_sub_scopes_terminated);
	}


	auto ScopeLevel::isFunctionTerminated() const -> bool {
		const auto lock = std::scoped_lock(this->sub_scopes_and_stmt_block_lock);
		return this->hasStmtBlock() && this->_stmt_block->isFunctionTerminated();
	}

	auto ScopeLevel::isLabelTerminated() const -> bool {
		const auto lock = std::scoped_lock(this->sub_scopes_and_stmt_block_lock);
		return this->hasStmtBlock() && this->_stmt_block->isLabelTerminated();
	}

	auto ScopeLevel::isLoopTerminated() const -> bool {
		const auto lock = std::scoped_lock(this->sub_scopes_and_stmt_block_lock);
		return this->hasStmtBlock() && this->_stmt_block->isLoopTerminated();
	}
	
	auto ScopeLevel::allTerminatedSubScopesAreLabelTerminated() const -> bool {
		const auto lock = std::scoped_lock(this->sub_scopes_and_stmt_block_lock);
		return this->num_sub_scopes_terminated == this->num_sub_scopes_label_terminated;
	}

	auto ScopeLevel::anySubScopesAreLoopTerminated() const -> bool {
		const auto lock = std::scoped_lock(this->sub_scopes_and_stmt_block_lock);
		return this->num_sub_scopes_loop_terminated != 0;
	}

	auto ScopeLevel::numUnterminatedSubScopes() const -> unsigned {
		const auto lock = std::scoped_lock(this->sub_scopes_and_stmt_block_lock);
		return this->num_sub_scopes - this->num_sub_scopes_terminated;
	}



	auto ScopeLevel::resetSubScopes() -> void {
		this->num_sub_scopes = 0;
		this->num_sub_scopes_terminated = 0;
		this->num_sub_scopes_loop_terminated = 0;
	}






	auto ScopeLevel::addIdent(std::string_view ident, sema::FuncID id, const Context& context) -> AddIdentResult {
		const auto lock = std::scoped_lock(this->idents_lock);

		if(this->disallowed_idents_for_shadowing.contains(ident)){ return evo::Unexpected(true); }

		const std::unordered_map<std::string_view, IdentID>::iterator ident_find = this->ids.find(ident);
		if(ident_find == this->ids.end()){
			IdentID& new_ident_id = this->ids.emplace(ident, IdentID()).first->second;
			new_ident_id.as<FuncOverloadList>().funcs.emplace_back(
				evo::Variant<sema::FuncID, sema::TemplatedFuncID>(id)
			);
			return &new_ident_id;

		}else{
			if(ident_find->second.is<FuncOverloadList>()){
				OverloadList& overload_list = ident_find->second.as<FuncOverloadList>().funcs;

				const sema::Func& new_sema = context.getSemaBuffer().getFunc(id);
				
				for(const evo::Variant<sema::FuncID, sema::TemplatedFuncID>& overload : overload_list){
					if(overload.is<sema::TemplatedFuncID>()){ continue; };

					const sema::Func& overload_sema = context.getSemaBuffer().getFunc(overload.as<sema::FuncID>());
					if(overload_sema.instanceID != std::numeric_limits<uint32_t>::max()){ continue; }

					if(new_sema.isEquivalentOverload(overload_sema, context)){ return evo::Unexpected(false); }
				}

				overload_list.emplace_back(evo::Variant<sema::FuncID, sema::TemplatedFuncID>(id));
				return &ident_find->second;
			}else{
				return evo::Unexpected(false);
			}
		}
	}



	auto ScopeLevel::addIdent(std::string_view ident, MethodOverloadFlag, sema::FuncID id, const Context& context)
	-> AddIdentResult {
		const auto lock = std::scoped_lock(this->idents_lock);

		if(this->disallowed_idents_for_shadowing.contains(ident)){ return evo::Unexpected(true); }

		const std::unordered_map<std::string_view, IdentID>::iterator ident_find = this->ids.find(ident);
		if(ident_find == this->ids.end()){
			IdentID& new_ident_id = this->ids.emplace(ident, IdentID(MethodOverloadList())).first->second;
			new_ident_id.as<MethodOverloadList>().funcs.emplace_back(
				evo::Variant<sema::FuncID, sema::TemplatedFuncID>(id)
			);
			return &new_ident_id;

		}else{
			if(ident_find->second.is<MethodOverloadList>()){
				OverloadList& overload_list = ident_find->second.as<MethodOverloadList>().funcs;

				const sema::Func& new_sema = context.getSemaBuffer().getFunc(id);
				
				for(const evo::Variant<sema::FuncID, sema::TemplatedFuncID>& overload : overload_list){
					if(overload.is<sema::TemplatedFuncID>()){ continue; };

					const sema::Func& overload_sema = context.getSemaBuffer().getFunc(overload.as<sema::FuncID>());
					if(overload_sema.instanceID != std::numeric_limits<uint32_t>::max()){ continue; }

					if(new_sema.isEquivalentOverload(overload_sema, context)){ return evo::Unexpected(false); }
				}

				overload_list.emplace_back(evo::Variant<sema::FuncID, sema::TemplatedFuncID>(id));
				return &ident_find->second;
			}else{
				return evo::Unexpected(false);
			}
		}
	}




	auto ScopeLevel::addIdent(std::string_view ident, sema::TemplatedFuncID id) -> AddIdentResult {
		const auto lock = std::scoped_lock(this->idents_lock);

		if(this->disallowed_idents_for_shadowing.contains(ident)){ return evo::Unexpected(true); }

		const std::unordered_map<std::string_view, IdentID>::iterator ident_find = this->ids.find(ident);
		if(ident_find == this->ids.end()){
			IdentID& new_ident_id = this->ids.emplace(ident, IdentID()).first->second;
			new_ident_id.as<FuncOverloadList>().funcs.emplace_back(
				evo::Variant<sema::FuncID, sema::TemplatedFuncID>(id)
			);
			return &new_ident_id;

		}else{
			if(ident_find->second.is<FuncOverloadList>()){
				ident_find->second.as<FuncOverloadList>().funcs.emplace_back(
					evo::Variant<sema::FuncID, sema::TemplatedFuncID>(id)
				);
				return &ident_find->second;
			}else{
				return evo::Unexpected(false);
			}
		}
	}


	auto ScopeLevel::addIdent(std::string_view ident, MethodOverloadFlag, sema::TemplatedFuncID id) -> AddIdentResult {
		const auto lock = std::scoped_lock(this->idents_lock);

		if(this->disallowed_idents_for_shadowing.contains(ident)){ return evo::Unexpected(true); }

		const std::unordered_map<std::string_view, IdentID>::iterator ident_find = this->ids.find(ident);
		if(ident_find == this->ids.end()){
			IdentID& new_ident_id = this->ids.emplace(ident, IdentID(MethodOverloadList())).first->second;
			new_ident_id.as<MethodOverloadList>().funcs.emplace_back(
				evo::Variant<sema::FuncID, sema::TemplatedFuncID>(id)
			);
			return &new_ident_id;

		}else{
			if(ident_find->second.is<MethodOverloadList>()){
				ident_find->second.as<MethodOverloadList>().funcs.emplace_back(
					evo::Variant<sema::FuncID, sema::TemplatedFuncID>(id)
				);
				return &ident_find->second;
			}else{
				return evo::Unexpected(false);
			}
		}
	}


	auto ScopeLevel::addIdent(std::string_view ident, sema::FuncAliasID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, sema::VarID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, sema::GlobalVarID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, sema::ParamID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, sema::VariadicParamID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, ExtractedVariadicParam id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, sema::ReturnParamID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, sema::ErrorReturnParamID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, sema::BlockExprOutputID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, sema::ExceptParamID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, sema::ForParamID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, sema::OptCondUnwrapID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(
		std::string_view ident,
		SourceID id,
		Token::ID location,
		std::optional<EncapsulatingSymbolID> parent,
		bool is_priv
	) -> AddIdentResult {
		const auto lock = std::scoped_lock(this->idents_lock);

		if(this->ids.contains(ident)){ return evo::Unexpected(false); }
		if(this->disallowed_idents_for_shadowing.contains(ident)){ return evo::Unexpected(true); }
		
		return &this->ids.emplace(ident, ModuleInfo(id, location, parent, is_priv)).first->second;
	}

	auto ScopeLevel::addIdent(
		std::string_view ident,
		CFamilySourceID id,
		Token::ID location,
		std::optional<EncapsulatingSymbolID> parent,
		bool is_priv
	) -> AddIdentResult {
		const auto lock = std::scoped_lock(this->idents_lock);

		if(this->ids.contains(ident)){ return evo::Unexpected(false); }
		if(this->disallowed_idents_for_shadowing.contains(ident)){ return evo::Unexpected(true); }
		
		return &this->ids.emplace(ident, CFamilyModuleInfo(id, location, parent, is_priv)).first->second;
	}


	auto ScopeLevel::addIdent(std::string_view ident, BaseType::AliasID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, BaseType::DistinctAliasID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, BaseType::AliasTemplateID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, BaseType::StructID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, BaseType::UnionID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, BaseType::EnumID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, BaseType::InterfaceID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, sema::TemplatedStructID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, sema::StructAliasTemplateID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}

	auto ScopeLevel::addIdent(std::string_view ident, sema::DeletedTypeID id) -> AddIdentResult {
		return this->add_ident_default_impl(ident, id);
	}




	auto ScopeLevel::addIdent(
		std::string_view ident, TemplateTypeParamFlag, TypeInfoVoidableID typeID, Token::ID location
	) -> AddIdentResult {
		const auto lock = std::scoped_lock(this->idents_lock);

		if(this->ids.contains(ident)){ return evo::Unexpected(false); }
		if(this->do_shadowing_checks && this->disallowed_idents_for_shadowing.contains(ident)){
			return evo::Unexpected(true);
		}

		return &this->ids.emplace(ident, TemplateTypeParam(typeID, location)).first->second;
	}


	auto ScopeLevel::addIdent(
		std::string_view ident, TemplateExprParamFlag, TypeInfoID typeID, sema::Expr value, Token::ID location
	) -> AddIdentResult {
		const auto lock = std::scoped_lock(this->idents_lock);

		if(this->ids.contains(ident)){ return evo::Unexpected(false); }
		if(this->do_shadowing_checks && this->disallowed_idents_for_shadowing.contains(ident)){
			return evo::Unexpected(true);
		}
		
		return &this->ids.emplace(ident, TemplateExprParam(typeID, value, location)).first->second;
	}

	auto ScopeLevel::addIdent(
		std::string_view ident, DeducedTypeFlag, TypeInfoVoidableID typeID, Token::ID location
	) -> AddIdentResult {
		const auto lock = std::scoped_lock(this->idents_lock);

		if(this->ids.contains(ident)){ return evo::Unexpected(false); }
		if(this->do_shadowing_checks && this->disallowed_idents_for_shadowing.contains(ident)){
			return evo::Unexpected(true);
		}

		return &this->ids.emplace(ident, DeducedType(typeID, location)).first->second;
	}

	auto ScopeLevel::addIdent(
		std::string_view ident, DeducedExprFlag, TypeInfoID typeID, sema::Expr value, Token::ID location
	) -> AddIdentResult {
		const auto lock = std::scoped_lock(this->idents_lock);

		if(this->ids.contains(ident)){ return evo::Unexpected(false); }
		if(this->do_shadowing_checks && this->disallowed_idents_for_shadowing.contains(ident)){
			return evo::Unexpected(true);
		}
		
		return &this->ids.emplace(ident, DeducedExpr(typeID, value, location)).first->second;
	}

	auto ScopeLevel::addIdent(std::string_view ident, MemberVarFlag, Token::ID location) -> AddIdentResult {
		const auto lock = std::scoped_lock(this->idents_lock);

		if(this->ids.contains(ident)){ return evo::Unexpected(false); }
		if(this->do_shadowing_checks && this->disallowed_idents_for_shadowing.contains(ident)){
			return evo::Unexpected(true);
		}

		return &this->ids.emplace(ident, MemberVar(location)).first->second;
	}


	auto ScopeLevel::addIdent(std::string_view ident, UnionFieldFlag, Token::ID location, uint32_t field_index)
	-> AddIdentResult {
		const auto lock = std::scoped_lock(this->idents_lock);

		if(this->ids.contains(ident)){ return evo::Unexpected(false); }
		if(this->do_shadowing_checks && this->disallowed_idents_for_shadowing.contains(ident)){
			return evo::Unexpected(true);
		}

		return &this->ids.emplace(ident, UnionField(location, field_index)).first->second;
	}


	auto ScopeLevel::addIdent(
		std::string_view ident, ForUnrollIndexFlag, TypeInfoID typeID, sema::Expr value, Token::ID location
	) -> AddIdentResult {
		const auto lock = std::scoped_lock(this->idents_lock);

		if(this->ids.contains(ident)){ return evo::Unexpected(false); }
		if(this->do_shadowing_checks && this->disallowed_idents_for_shadowing.contains(ident)){
			return evo::Unexpected(true);
		}
		
		return &this->ids.emplace(ident, ForUnrollIndex(typeID, value, location)).first->second;
	}




	auto ScopeLevel::disallowIdentForShadowing(std::string_view ident, const IdentID* id) -> bool {
		evo::debugAssert(id != nullptr, "`id` cannot be nullptr");

		if(this->do_shadowing_checks == false){ return true; }

		const auto lock = std::scoped_lock(this->idents_lock);

		const auto find = this->ids.find(ident);
		if(find != this->ids.end()){
			// make sure you can't shadow a member var or method
			return find->second.is<MemberVar>() || find->second.is<MethodOverloadList>();
		}

		this->disallowed_idents_for_shadowing.emplace(ident, id);
		return true;
	}



	auto ScopeLevel::lookupIdent(std::string_view ident) const -> const IdentID* {
		const auto lock = std::scoped_lock(this->idents_lock);

		const std::unordered_map<std::string_view, IdentID>::const_iterator ident_find = this->ids.find(ident);
		if(ident_find == this->ids.end()){ return nullptr; }

		return &ident_find->second;
	}


	auto ScopeLevel::lookupDisallowedIdentForShadowing(std::string_view ident) const -> const IdentID* {
		evo::debugAssert(this->do_shadowing_checks, "This scope level doesn't do shadowing checks");

		const auto lock = std::scoped_lock(this->idents_lock);

		const std::unordered_map<std::string_view, const IdentID*>::const_iterator ident_find =
			this->disallowed_idents_for_shadowing.find(ident);
		if(ident_find == this->disallowed_idents_for_shadowing.end()){ return nullptr; }

		return ident_find->second;
	}



	auto ScopeLevel::importIdentsFromAnotherScopeLevel(const ScopeLevel& other) -> void {
		const auto lock = std::scoped_lock(other.idents_lock, this->idents_lock);

		this->ids = other.ids;
		this->disallowed_idents_for_shadowing = other.disallowed_idents_for_shadowing;
	}



	auto ScopeLevel::addIdentLifetimeState(LifetimeStateID lifetime_state_id, LifetimeState state) -> void {
		evo::debugAssert(
			state != LifetimeState::UNINIT_WITH_DEFAULT || lifetime_state_id.is<ReturnParamAccessorLifetimeStateID>(),
			"Can only set LifetimeState::UNINIT_WITH_DEFAULT to a return param accessor value"
		);

		const auto lock = std::scoped_lock(this->lifetime_states_lock);
		this->lifetime_states.emplace(
			lifetime_state_id, LifetimeStateInfo(state, LifetimeStateInfo::DeclInfo())
		);
	}

	auto ScopeLevel::setIdentLifetimeState(LifetimeStateID lifetime_state_id, LifetimeState state, size_t this_scope_level_index)
	-> void {
		const auto lock = std::scoped_lock(this->lifetime_states_lock);

		auto find = this->lifetime_states.find(lifetime_state_id);

		if(find == this->lifetime_states.end()){
			this->lifetime_states.emplace(
				lifetime_state_id,
				LifetimeStateInfo(
					state,
					LifetimeStateInfo::ModifyInfo{.scope_level_index = this_scope_level_index, .num_sub_scopes = 0}
				)
			);

		}else{
			find->second.state = state;
		}
	}

	auto ScopeLevel::setIdentLifetimeStateFromSubScope(
		LifetimeStateID lifetime_state_id, LifetimeState state, size_t scope_level_index_where_set
	) -> evo::Expected<void, LifetimeStateID> {
		const auto lock = std::scoped_lock(this->lifetime_states_lock);

		auto find = this->lifetime_states.find(lifetime_state_id);

		if(find == this->lifetime_states.end()){
			this->lifetime_states.emplace(
				lifetime_state_id,
				LifetimeStateInfo(
					state,
					LifetimeStateInfo::ModifyInfo{.scope_level_index = scope_level_index_where_set, .num_sub_scopes = 1}
				)
			);
			return evo::Expected<void, LifetimeStateID>();

		}else{
			if(find->second.info.is<LifetimeStateInfo::DeclInfo>()){
				LifetimeStateInfo::DeclInfo& decl_info = find->second.info.as<LifetimeStateInfo::DeclInfo>();

				if(decl_info.potential_state_change.has_value()){
					if(state != *decl_info.potential_state_change){
						return evo::Unexpected<LifetimeStateID>(lifetime_state_id);
					}

					decl_info.num_sub_scopes += 1;
					return evo::Expected<void, LifetimeStateID>();

				}else{
					decl_info.potential_state_change = state;
					decl_info.num_sub_scopes += 1;
					return evo::Expected<void, LifetimeStateID>();
				}

			}else{
				evo::debugAssert(find->second.info.is<LifetimeStateInfo::ModifyInfo>(), "Unknown info kind");

				if(state != find->second.state){
					return evo::Unexpected<LifetimeStateID>(lifetime_state_id);
				}else{
					find->second.info.as<LifetimeStateInfo::ModifyInfo>().num_sub_scopes += 1;
					return evo::Expected<void, LifetimeStateID>();
				}
			}
		}
	}

	auto ScopeLevel::getIdentLifetimeState(LifetimeStateID lifetime_state_id, size_t this_scope_level_index) const
	-> std::optional<LifetimeState> {
		const auto lock = std::scoped_lock(this->lifetime_states_lock);

		const auto find = this->lifetime_states.find(lifetime_state_id);
		if(find == this->lifetime_states.end()){ return std::nullopt; }

		if(
			find->second.info.is<LifetimeStateInfo::ModifyInfo>()
			&& find->second.info.as<LifetimeStateInfo::ModifyInfo>().isPotential(this_scope_level_index)
		){
			return std::nullopt;
		}

		return find->second.state;
	}


	auto ScopeLevel::getLifetimeStateInfos() const
	-> evo::IterRange<std::unordered_map<LifetimeStateID, LifetimeStateInfo>::const_iterator> {
		return evo::IterRange<std::unordered_map<LifetimeStateID, LifetimeStateInfo>::const_iterator>(
			this->lifetime_states.cbegin(), this->lifetime_states.cend()
		);
	}

	auto ScopeLevel::getLifetimeStateInfos()
	-> evo::IterRange<std::unordered_map<LifetimeStateID, LifetimeStateInfo>::iterator> {
		return evo::IterRange<std::unordered_map<LifetimeStateID, LifetimeStateInfo>::iterator>(
			this->lifetime_states.begin(), this->lifetime_states.end()
		);
	}



	auto ScopeLevel::addLifetimeStateOfValueInDefer(LifetimeStateID id, LifetimeState lifetime_state) -> void {
		this->lifetime_states_of_value_in_defer.emplace_back(id, lifetime_state);
	}

	auto ScopeLevel::getLifetimeStateOfValuesInDefer() const -> evo::ArrayProxy<LifetimeStateOfValueInDefer> {
		return this->lifetime_states_of_value_in_defer;
	}




	auto ScopeLevel::add_ident_default_impl(std::string_view ident, auto id) -> AddIdentResult {
		const auto lock = std::scoped_lock(this->idents_lock);

		if(this->ids.contains(ident)){ return evo::Unexpected(false); }
		if(this->do_shadowing_checks && this->disallowed_idents_for_shadowing.contains(ident)){
			return evo::Unexpected(true);
		}
		
		return &this->ids.emplace(ident, id).first->second;
	}


}