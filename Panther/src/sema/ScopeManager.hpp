////////////////////////////////////////////////////////////////////////////////////
//                                                                                //
// Part of PCIT-CPP, under the Apache License v2.0 with LLVM and PCIT exceptions. //
// You may not use this file except in compliance with the License.               //
// See `https://github.com/PCIT-Project/PCIT-CPP/blob/main/LICENSE`for info.      //
//                                                                                //
////////////////////////////////////////////////////////////////////////////////////


#pragma once

#include <ranges>

#include <Evo.hpp>
#include <PCIT_core.hpp>

#include "./ScopeLevel.hpp"
#include "../../include/type_ids.hpp"


namespace pcit::panther::sema{


	class ScopeManager{
		public:
			class Scope{
				public:
					struct ID : public core::UniqueID<uint32_t, struct ID> {
						using core::UniqueID<uint32_t, ID>::UniqueID;
					};


				public:
					Scope() = default;
					~Scope() = default;
					

					///////////////////////////////////
					// scope level

					auto pushLevel(ScopeLevel::ID id) -> void { this->scope_levels.emplace_back(id); }

					// The type of `object_scope` must be one of the ones in EncapsulatingSymbolID
					auto pushLevel(ScopeLevel::ID id, auto&& object_scope) -> void {
						this->pushLevel(id);
						this->encapsulating_symbols.emplace_back(
							EncapsulatingSymbolID(std::move(object_scope)), uint32_t(this->scope_levels.size())
						);
					}

					// The type of `object_scope` must be one of the ones in EncapsulatingSymbolID
					auto pushLevel(ScopeLevel::ID id, const auto& object_scope) -> void {
						this->pushLevel(id);
						this->encapsulating_symbols.emplace_back(
							EncapsulatingSymbolID(object_scope), uint32_t(this->scope_levels.size())
						);
					}

					auto popLevel() -> void {
						evo::debugAssert(!this->scope_levels.empty(), "cannot pop scope level as there are none");

						if(
							this->inEncapsulatingSymbol() && 
							this->encapsulating_symbols.back().scope_level_index == uint32_t(this->scope_levels.size())
						){
							this->encapsulating_symbols.pop_back();
						}
						
						this->scope_levels.pop_back();
					}

					[[nodiscard]] auto isGlobalScope() const -> bool { return this->scope_levels.size() == 1; }
					[[nodiscard]] auto getGlobalLevel() const -> ScopeLevel::ID { return this->scope_levels.front(); }
					[[nodiscard]] auto getCurrentLevel() const -> ScopeLevel::ID { return this->scope_levels.back(); }


					[[nodiscard]] auto size() const -> size_t { return this->scope_levels.size(); }

					// note: these are purposely reverse iterators
					[[nodiscard]] auto begin() -> evo::SmallVector<ScopeLevel::ID>::reverse_iterator {
						return this->scope_levels.rbegin();
					}
					[[nodiscard]] auto begin() const -> evo::SmallVector<ScopeLevel::ID>::const_reverse_iterator {
						return this->scope_levels.rbegin();
					}

					[[nodiscard]] auto end() -> evo::SmallVector<ScopeLevel::ID>::reverse_iterator {
						return this->scope_levels.rend();
					}
					[[nodiscard]] auto end() const -> evo::SmallVector<ScopeLevel::ID>::const_reverse_iterator {
						return this->scope_levels.rend();
					}


					[[nodiscard]] auto rbegin() -> evo::SmallVector<ScopeLevel::ID>::iterator {
						return this->scope_levels.begin();
					}
					[[nodiscard]] auto rbegin() const -> evo::SmallVector<ScopeLevel::ID>::const_iterator {
						return this->scope_levels.begin();
					}

					[[nodiscard]] auto rend() -> evo::SmallVector<ScopeLevel::ID>::iterator {
						return this->scope_levels.end();
					}
					[[nodiscard]] auto rend() const -> evo::SmallVector<ScopeLevel::ID>::const_iterator {
						return this->scope_levels.end();
					}



					///////////////////////////////////
					// encapsulating symbol

					// pushing / popping happens automatically with `pushLevel` / `popLevel`

					[[nodiscard]] auto inEncapsulatingSymbol() const -> bool {
						return !this->encapsulating_symbols.empty();
					}
					[[nodiscard]] auto getCurrentEncapsulatingSymbol() const -> const EncapsulatingSymbolID& {
						evo::debugAssert(this->inEncapsulatingSymbol(), "not in encapsulating symbol");
						return this->encapsulating_symbols.back().encapsulating_symbol_id;
					}
					[[nodiscard]] auto getCurrentEncapsulatingSymbolIfExists() const
					-> std::optional<EncapsulatingSymbolID> {
						if(this->inEncapsulatingSymbol()){ return this->getCurrentEncapsulatingSymbol(); }
						return std::nullopt;
					}
					[[nodiscard]] auto getParentEncapsulatingSymbol() const -> const EncapsulatingSymbolID& {
						evo::debugAssert(this->inEncapsulatingSymbol(), "not in encapsulating symbol");
						evo::debugAssert(this->encapsulating_symbols.size() >= 2, "no parent encapsulating symbol");

						const size_t parent_index = this->encapsulating_symbols.size() - 2;
						return this->encapsulating_symbols[parent_index].encapsulating_symbol_id;
					}

					[[nodiscard]] auto getCurrentEncapsulatingSymbolIndex() const -> uint32_t {
						if(this->encapsulating_symbols.empty()){ return 0; }
						return this->encapsulating_symbols.back().scope_level_index - 1;
					}

					[[nodiscard]] auto inObjectMainScope() const -> bool {
						evo::debugAssert(this->inEncapsulatingSymbol(), "not in encapsulating symbol");
						return this->encapsulating_symbols.back().scope_level_index == this->size();
					}


					[[nodiscard]] auto getCurrentTypeScopeIfExists() const -> std::optional<EncapsulatingSymbolID> {
						for(
							const EncapsulatingSymbolData& encapsulating_symbol_data
							: this->encapsulating_symbols | std::views::reverse
						){
							EncapsulatingSymbolID encapsulating_symbol_id =
								encapsulating_symbol_data.encapsulating_symbol_id;

							if(
								encapsulating_symbol_id.is<BaseType::Struct::ID>()
								|| encapsulating_symbol_id.is<BaseType::Union::ID>()
								|| encapsulating_symbol_id.is<BaseType::Enum::ID>()
								|| encapsulating_symbol_id.is<BaseType::Interface::ID>()
								|| encapsulating_symbol_id.is<EncapsulatingSymbolID::InterfaceImplInfo>()
							){
								return encapsulating_symbol_id;
							}
						}

						return std::nullopt;
					}

					[[nodiscard]] auto getCurrentInterfaceSymbolIfExists() const
					-> std::optional<EncapsulatingSymbolID> {
						for(
							const EncapsulatingSymbolData& encapsulating_symbol_data
							: this->encapsulating_symbols | std::views::reverse
						){
							if(encapsulating_symbol_data.encapsulating_symbol_id.is<BaseType::Interface::ID>()){
								return encapsulating_symbol_data.encapsulating_symbol_id;
							}
						}

						return std::nullopt;
					}

					[[nodiscard]] auto getCurrentEnumScopeIfExists() const -> std::optional<BaseType::Enum::ID> {
						for(
							const EncapsulatingSymbolData& encapsulating_symbol_data
							: this->encapsulating_symbols | std::views::reverse
						){
							if(encapsulating_symbol_data.encapsulating_symbol_id.is<BaseType::Enum::ID>()){
								return encapsulating_symbol_data.encapsulating_symbol_id.as<BaseType::Enum::ID>();
							}
						}

						return std::nullopt;
					}


					[[nodiscard]] auto getCurrentEncapsulatingSymbolLevel() const -> ScopeLevel::ID {
						return this->scope_levels[this->encapsulating_symbols.back().scope_level_index - 1];
					}



					auto addThisParam(sema::Param::ID param_id) -> void {
						evo::debugAssert(
							this->encapsulating_symbols.empty() == false
								&& this->encapsulating_symbols.back().encapsulating_symbol_id.is<sema::Func::ID>(),
							"Cannot set [this] param not in an a func encapsulating symbol"
						);

						evo::debugAssert(
							this->encapsulating_symbols.back().this_param.has_value() == false,
							"[this] param was already set for this function scope"
						);

						this->encapsulating_symbols.back().this_param = param_id;
					}


					[[nodiscard]] auto getThisParam() const -> std::optional<sema::Param::ID> {
						evo::debugAssert(
							this->encapsulating_symbols.empty() == false
								&& this->encapsulating_symbols.back().encapsulating_symbol_id.is<sema::Func::ID>(),
							"Cannot get [this] param not in an a func encapsulating symbol"
						);

						return this->encapsulating_symbols.back().this_param;
					}


					///////////////////////////////////
					// template instantiation types

					auto pushTemplateDeclInstantiationTypesScope() -> void {
						this->template_decl_instantiation_types.emplace_back();
					}

					auto popTemplateDeclInstantiationTypesScope() -> void {
						evo::debugAssert(
							this->template_decl_instantiation_types.empty() == false,
							"no template instantiation type scopes exist"
						);

						this->template_decl_instantiation_types.pop_back();
					}

					auto addTemplateDeclInstantiationType(
						std::string_view ident, std::optional<TypeInfo::VoidableID> type
					) -> void {
						evo::debugAssert(
							this->template_decl_instantiation_types.empty() == false,
							"no template instantiation type scopes exist"
						);

						this->template_decl_instantiation_types.back().emplace(ident, type);
					}

					auto lookupTemplateDeclInstantiationType(std::string_view ident) const
					-> evo::Result<std::optional<TypeInfo::VoidableID>> {
						if(this->template_decl_instantiation_types.empty()){ return evo::resultError; }
						
						const auto find = this->template_decl_instantiation_types.back().find(ident);
						if(find == this->template_decl_instantiation_types.back().end()){ return evo::resultError; }
						return find->second;
					}


				private:
					struct EncapsulatingSymbolData{
						EncapsulatingSymbolID encapsulating_symbol_id;
						uint32_t scope_level_index;
						std::optional<sema::Param::ID> this_param;
					};

					// TODO(PERF): use a stack?
					evo::SmallVector<ScopeLevel::ID> scope_levels{};
					evo::SmallVector<EncapsulatingSymbolData> encapsulating_symbols{};
					evo::SmallVector<
						std::unordered_map<std::string_view, std::optional<TypeInfo::VoidableID>>
					> template_decl_instantiation_types{};
			};

		public:
			ScopeManager() = default;
			~ScopeManager() = default;


			[[nodiscard]] auto getScope(Scope::ID id) const -> const Scope& {
				return this->scopes[id];
			}

			[[nodiscard]] auto getScope(Scope::ID id) -> Scope& {
				return this->scopes[id];
			}

			[[nodiscard]] auto createScope() -> Scope::ID {
				return this->scopes.emplace_back();
			}

			[[nodiscard]] auto copyScope(Scope::ID id) -> Scope::ID {
				return this->scopes.emplace_back(this->getScope(id));
			}


			[[nodiscard]] auto getLevel(ScopeLevel::ID id) const -> const ScopeLevel& {
				return this->levels[id];
			}

			[[nodiscard]] auto getLevel(ScopeLevel::ID id) -> ScopeLevel& {
				return this->levels[id];
			}

			[[nodiscard]] auto createLevel(auto&&... args) -> ScopeLevel::ID {
				return this->levels.emplace_back(std::forward<decltype(args)>(args)...);
			}

	
		private:
			core::SyncLinearStepAlloc<ScopeLevel, ScopeLevel::ID> levels{};
			core::SyncLinearStepAlloc<Scope, Scope::ID> scopes{};
	};



}



namespace pcit::core{

	template<>
	struct OptionalInterface<panther::sema::ScopeManager::Scope::ID>{
		static constexpr auto init(panther::sema::ScopeManager::Scope::ID* id) -> void {
			std::construct_at(id, std::numeric_limits<uint32_t>::max());
		}

		static constexpr auto has_value(const panther::sema::ScopeManager::Scope::ID& id) -> bool {
			return id.get() != std::numeric_limits<uint32_t>::max();
		}
	};

}



namespace std{


	template<>
	class optional<pcit::panther::sema::ScopeManager::Scope::ID> 
		: public pcit::core::Optional<pcit::panther::sema::ScopeManager::Scope::ID>{
		public:
			using pcit::core::Optional<pcit::panther::sema::ScopeManager::Scope::ID>::Optional;

			using pcit::core::Optional<pcit::panther::sema::ScopeManager::Scope::ID>::operator=;
	};

	
}

