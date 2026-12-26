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

#include "../../include/Context.hpp"
#include "../sema/sema.hpp"

namespace pcit::panther{


	class SymbolProcBuilder{
		public:
			SymbolProcBuilder(Context& _context, Source& _source) : context(_context), source(_source) {
				this->symbol_namespaces.emplace_back(&this->source.global_symbol_procs);
			}
			~SymbolProcBuilder() = default;

			enum class NonTemplateDependentMode{
				ONLY,
				EVERYTHING_ELSE,
			};
			enum class NonTemplateDependentRequirement{
				EITHER,
				MUST_HAVE,
				MUST_NOT_HAVE,
			};
			[[nodiscard]] auto build(
				const AST::Node& stmt,
				NonTemplateDependentMode non_template_dependent_mode = NonTemplateDependentMode::EVERYTHING_ELSE,
				NonTemplateDependentRequirement non_template_dependent_requirement
					= NonTemplateDependentRequirement::EITHER
			) -> evo::Result<SymbolProc::ID>;

			// for struct
			[[nodiscard]] auto buildTemplateInstance(
				const SymbolProc& template_symbol_proc,
				BaseType::StructTemplate::Instantiation& instantiation,
				sema::ScopeManager::Scope::ID sema_scope_id,
				BaseType::StructTemplate::ID struct_template_id,
				uint32_t instantiation_id,
				evo::SmallVector<Diagnostic::Location>&& instantiation_locations
			) -> evo::Result<SymbolProc::ID>;

			// for func
			[[nodiscard]] auto buildTemplateInstance(
				const SymbolProc& template_symbol_proc,
				sema::TemplatedFunc::ID templated_func_id,
				sema::TemplatedFunc::Instantiation& instantiation,
				sema::ScopeManager::Scope::ID sema_scope_id,
				uint32_t instantiation_id,
				evo::SmallVector<std::optional<TypeInfo::ID>>&& arg_types,
				evo::SmallVector<Diagnostic::Location>&& instantiation_locations
			) -> evo::Result<SymbolProc::ID>;

			// for alias
			[[nodiscard]] auto buildTemplateInstance(
				const SymbolProc& template_symbol_proc,
				BaseType::AliasTemplate::Instantiation& instantiation,
				sema::ScopeManager::Scope::ID sema_scope_id,
				BaseType::AliasTemplate::ID alias_template_id,
				uint32_t instantiation_id,
				evo::SmallVector<Diagnostic::Location>&& instantiation_locations
			) -> evo::Result<SymbolProc::ID>;



			[[nodiscard]] auto buildInterfaceImplDeducer(
				const BaseType::Interface::DeducerImpl& deducer_impl,
				BaseType::Interface::Impl& created_impl,
				SymbolProc* parent_interface_symbol_proc,
				sema::ScopeManager::Scope::ID sema_scope_id,
				TypeInfo::ID instantiation_type_id,
				evo::SmallVector<Diagnostic::Location>&& instantiation_locations
			) -> SymbolProc::ID;

		private:
			[[nodiscard]] auto get_symbol_ident(const AST::Node& stmt) -> evo::Result<std::string_view>;

			[[nodiscard]] auto build_var_def(
				const AST::Node& stmt, NonTemplateDependentMode non_template_dependent_mode
			) -> evo::Result<>;
			[[nodiscard]] auto build_func_def(
				const AST::Node& stmt, NonTemplateDependentMode non_template_dependent_mode
			) -> evo::Result<>;
			[[nodiscard]] auto build_deleted_special_method(const AST::Node& stmt) -> evo::Result<>;
			[[nodiscard]] auto build_func_alias_def(
				const AST::Node& stmt, NonTemplateDependentMode non_template_dependent_mode
			) -> evo::Result<>;
			[[nodiscard]] auto build_alias_def(
				const AST::Node& stmt, NonTemplateDependentMode non_template_dependent_mode
			) -> evo::Result<>;
			[[nodiscard]] auto build_struct_def(
				const AST::Node& stmt, NonTemplateDependentMode non_template_dependent_mode
			) -> evo::Result<>;
			[[nodiscard]] auto build_union_def(
				const AST::Node& stmt, NonTemplateDependentMode non_template_dependent_mode
			) -> evo::Result<>;
			[[nodiscard]] auto build_enum_def(
				const AST::Node& stmt, NonTemplateDependentMode non_template_dependent_mode
			) -> evo::Result<>;
			[[nodiscard]] auto build_interface_def(
				const AST::Node& stmt, NonTemplateDependentMode non_template_dependent_mode
			) -> evo::Result<>;
			[[nodiscard]] auto build_deleted_type_def(const AST::Node& stmt) -> evo::Result<>;
			[[nodiscard]] auto build_interface_impl(const AST::Node& stmt) -> evo::Result<>;
			[[nodiscard]] auto build_when_conditional(
				const AST::Node& stmt, NonTemplateDependentMode non_template_dependent_mode
			) -> evo::Result<>;
			[[nodiscard]] auto build_when_switch(
				const AST::Node& stmt, NonTemplateDependentMode non_template_dependent_mode
			) -> evo::Result<>;
			[[nodiscard]] auto build_func_call(const AST::Node& stmt) -> evo::Result<>;

			template<bool NEEDS_DEF>
			[[nodiscard]] auto analyze_type(const AST::Type& ast_type) -> evo::Result<SymbolProc::TypeID>;

			template<bool NEEDS_DEF>
			[[nodiscard]] auto analyze_type_term(const AST::Type& ast_type) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool NEEDS_DEF>
			[[nodiscard]] auto analyze_type_base(const AST::Node& ast_type_base) -> evo::Result<SymbolProc::TermInfoID>;


			[[nodiscard]] auto analyze_stmt(const AST::Node& stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_local_var(const AST::VarDef& var) -> evo::Result<>;
			[[nodiscard]] auto analyze_local_func(const AST::Node& stmt) -> evo::Result<>; // yes, param AST::Node is correct
			[[nodiscard]] auto analyze_local_func_alias(const AST::FuncAliasDef& stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_local_alias(const AST::AliasDef& alias_def) -> evo::Result<>;
			[[nodiscard]] auto analyze_local_struct(const AST::Node& stmt) -> evo::Result<>; // yes, param AST::Node is correct
			[[nodiscard]] auto analyze_local_union(const AST::Node& stmt) -> evo::Result<>; // yes, param AST::Node is correct
			[[nodiscard]] auto analyze_local_enum(const AST::Node& stmt) -> evo::Result<>; // yes, param AST::Node is correct
			[[nodiscard]] auto analyze_local_interface(const AST::Node& stmt) -> evo::Result<>; // yes, param AST::Node is correct
			[[nodiscard]] auto analyze_interface_member(const AST::InterfaceMember& interface_member) -> evo::Result<>;
			[[nodiscard]] auto analyze_local_deleted_type(const AST::Node& stmt) -> evo::Result<>; // yes, param AST::Node is correct
			[[nodiscard]] auto analyze_return(const AST::Return& return_stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_error(const AST::Error& error_stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_unreachable(const AST::Unreachable& unreachable_token) -> evo::Result<>;
			[[nodiscard]] auto analyze_break(const AST::Break& break_stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_continue(const AST::Continue& continue_stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_delete(const AST::Delete& delete_stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_conditional(const AST::Conditional& conditional_stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_when_cond(const AST::WhenConditional& when_stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_when_switch(const AST::WhenSwitch& when_switch_stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_while(const AST::While& while_stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_for(const AST::For& for_stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_switch(const AST::Switch& switch_stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_defer(const AST::Defer& defer_stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_stmt_block(const AST::Block& stmt_block) -> evo::Result<>;
			[[nodiscard]] auto analyze_func_call(const AST::FuncCall& func_call) -> evo::Result<>;
			[[nodiscard]] auto analyze_assignment(const AST::Infix& infix) -> evo::Result<>;
			[[nodiscard]] auto analyze_multi_assign(const AST::MultiAssign& multi_assign) -> evo::Result<>;
			[[nodiscard]] auto analyze_try_else(const AST::TryElse& try_else) -> evo::Result<>;
			[[nodiscard]] auto analyze_unsafe(const AST::Unsafe& unsafe_stmt) -> evo::Result<>;
			[[nodiscard]] auto analyze_asm(const AST::Asm& asm_stmt) -> evo::Result<>;


			template<bool IS_COMPTIME>
			[[nodiscard]] auto analyze_term(const AST::Node& expr) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto analyze_expr(
				const AST::Node& expr, std::optional<SymbolProc::TermInfoID> assign_target = std::nullopt
			) -> evo::Result<SymbolProc::TermInfoID>;

			[[nodiscard]] auto analyze_expr_decl(
				const AST::Node& expr, std::optional<SymbolProc::TermInfoID> assign_target = std::nullopt
			) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto analyze_erroring_expr(
				const AST::Node& expr, std::optional<SymbolProc::TermInfoID> assign_target = std::nullopt
			) -> evo::Result<SymbolProc::TermInfoID>;

			[[nodiscard]] auto analyze_erroring_expr_decl(
				const AST::Node& expr, std::optional<SymbolProc::TermInfoID> assign_target = std::nullopt
			) -> evo::Result<SymbolProc::TermInfoID>;

			// DO NOT CALL THIS DIRECTLY, USE ONE OF THE ABOVE FUNCTIONS!!!
			template<bool IS_COMPTIME, bool MUST_BE_EXPR, bool ERRORS, bool NEEDS_DEF>
			[[nodiscard]] auto _analyze_term_impl(
				const AST::Node& expr, std::optional<SymbolProc::TermInfoID> assign_target = std::nullopt
			) -> evo::Result<SymbolProc::TermInfoID>;			


			template<bool IS_COMPTIME>
			[[nodiscard]] auto analyze_expr_block(const AST::Node& node) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool IS_COMPTIME, bool ERRORS>
			[[nodiscard]] auto analyze_expr_func_call(const AST::Node& node) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto analyze_expr_indexer(const AST::Node& node) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto analyze_expr_templated(const AST::Node& node) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool IS_COMPTIME, bool ERRORS>
			[[nodiscard]] auto analyze_expr_prefix(
				const AST::Node& node, std::optional<SymbolProc::TermInfoID> assign_target
			) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto analyze_expr_infix(const AST::Node& node) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto analyze_expr_postfix(const AST::Node& node) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool IS_COMPTIME, bool ERRORS>
			[[nodiscard]] auto analyze_expr_new(
				const AST::Node& node, std::optional<SymbolProc::TermInfoID> assign_target
			) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto analyze_expr_array_init_new(const AST::Node& node)
				-> evo::Result<SymbolProc::TermInfoID>;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto analyze_expr_designated_init_new(const AST::Node& node)
				-> evo::Result<SymbolProc::TermInfoID>;

			[[nodiscard]] auto analyze_expr_try_else(
				const AST::Node& node, std::optional<SymbolProc::TermInfoID> assign_target
			) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto analyze_expr_try_catch(
				const AST::Node& node, std::optional<SymbolProc::TermInfoID> assign_target
			) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool IS_COMPTIME, bool ERRORS>
			[[nodiscard]] auto analyze_expr_unsafe(
				const AST::Node& node, std::optional<SymbolProc::TermInfoID> assign_target
			) -> evo::Result<SymbolProc::TermInfoID>;

			[[nodiscard]] auto analyze_expr_asm(const AST::Node& node) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool NEEDS_DEF>
			[[nodiscard]] auto analyze_expr_ident(const AST::Node& node) -> evo::Result<SymbolProc::TermInfoID>;

			[[nodiscard]] auto analyze_expr_intrinsic(const AST::Node& node) -> evo::Result<SymbolProc::TermInfoID>;

			template<bool NEEDS_DEF>
			[[nodiscard]] auto analyze_expr_type_this(const AST::Node& node) -> evo::Result<SymbolProc::TermInfoID>;

			[[nodiscard]] auto analyze_expr_literal(const Token::ID& literal) -> evo::Result<SymbolProc::TermInfoID>;
			[[nodiscard]] auto analyze_expr_uninit(const Token::ID& uninit_token)
				-> evo::Result<SymbolProc::TermInfoID>;
			[[nodiscard]] auto analyze_expr_zeroinit(const Token::ID& zeroinit_token)
				-> evo::Result<SymbolProc::TermInfoID>;
			[[nodiscard]] auto analyze_expr_this(const Token::ID& node) -> evo::Result<SymbolProc::TermInfoID>;


			[[nodiscard]] auto analyze_attributes(const AST::AttributeBlock& attribute_block)
				-> evo::Result<evo::SmallVector<SymbolProc::Instruction::AttributeParams>>;


			[[nodiscard]] auto analyze_priority_and_builtin_attribute(const AST::AttributeBlock& attribute_block)
				-> evo::Result<>;

			using ShouldSkipSymbol = bool;
			[[nodiscard]] auto analyze_attribute_non_template_depeneded(
				const AST::AttributeBlock& attribute_block, NonTemplateDependentMode non_template_dependent_mode
			) -> evo::Result<ShouldSkipSymbol>;

			[[nodiscard]] auto analyze_template_param_pack(const AST::TemplatePack& template_pack)
				-> evo::Result<evo::SmallVector<SymbolProc::Instruction::TemplateParamInfo>>;


			[[nodiscard]] auto is_deducer(const AST::Node& node) const -> bool;
			[[nodiscard]] auto is_named_deducer(const AST::Node& node) const -> bool;




			auto add_instruction(auto&& instruction) -> SymbolProc::Instruction {
				return this->get_current_symbol().symbol_proc.instructions.emplace_back(std::move(instruction));
			}


			auto create_term_info() -> SymbolProc::TermInfoID {
				EVO_DEFER([&](){ this->get_current_symbol().num_term_infos += 1; });
				return SymbolProc::TermInfoID(this->get_current_symbol().num_term_infos);
			}

			auto create_type() -> SymbolProc::TypeID {
				EVO_DEFER([&](){ this->get_current_symbol().num_type_ids += 1; });
				return SymbolProc::TypeID(this->get_current_symbol().num_type_ids);
			}

			auto create_struct_instantiation() -> SymbolProc::StructInstantiationID {
				EVO_DEFER([&](){ this->get_current_symbol().num_struct_instantiations += 1; });
				return SymbolProc::StructInstantiationID(this->get_current_symbol().num_struct_instantiations);
			}


			auto emit_fatal(std::string&& string, const auto& node, auto&&... args) -> void {
				this->context.emitFatal(
					std::move(string), this->get_location(node), std::forward<decltype(args)>(args)...
				);
			}

			auto emit_error(std::string&& string, const auto& node, auto&&... args) -> void {
				this->context.emitError(
					std::move(string), this->get_location(node), std::forward<decltype(args)>(args)...
				);
			}

			auto emit_warning(std::string&& string, const auto& node, auto&&... args) -> void {
				this->context.emitWarning(
					std::move(string), this->get_location(node), std::forward<decltype(args)>(args)...
				);
			}


			auto get_location(Diagnostic::Location::None) const -> Diagnostic::Location {
				return Diagnostic::Location::NONE;
			}

			auto get_location(const auto& node) const -> Diagnostic::Location {
				return Diagnostic::Location::get(node, this->source);
			}


			///////////////////////////////////
			// scoping

			struct SymbolProcInfo{
				SymbolProc::ID symbol_proc_id;
				SymbolProc& symbol_proc;
				uint32_t num_term_infos = 0;
				uint32_t num_type_ids = 0;
				uint32_t num_struct_instantiations = 0;
				bool is_template = false;
				bool is_non_template_dependent = false;

				auto operator=(const SymbolProcInfo& rhs) -> SymbolProcInfo& {
					static_assert(std::is_trivially_destructible<SymbolProcInfo>(), "requires destructor here");
					std::construct_at(this, rhs);
					return *this;
				}
			};

			[[nodiscard]] auto is_child_symbol() const -> bool { return this->symbol_proc_infos.size() > 1; }

			[[nodiscard]] auto get_parent_symbol() -> SymbolProcInfo& {
				evo::debugAssert(this->is_child_symbol(), "Not in child symbol");
				return this->symbol_proc_infos[this->symbol_proc_infos.size() - 2];
			}

			[[nodiscard]] auto get_current_symbol() -> SymbolProcInfo& {
				return this->symbol_proc_infos.back();
			}
	
		private:
			Context& context;
			Source& source;


			evo::SmallVector<SymbolProcInfo> symbol_proc_infos{};
			using SymbolScope = evo::SmallVector<SymbolProc::ID>;
			evo::SmallVector<SymbolScope*> symbol_scopes{}; // nullptr if is function or interface
			evo::SmallVector<SymbolProc::Namespace*> symbol_namespaces{}; // nullptr if function or interface
	};



	[[nodiscard]] inline auto build_symbol_procs(Context& context, Source::ID source_id) -> evo::Result<> {
		Source& source = context.getSourceManager()[source_id];

		for(const AST::Node& ast_node : source.getASTBuffer().getGlobalStmts()){
			if(SymbolProcBuilder(context, source).build(ast_node).isError()){ return evo::resultError; }
		}

		return evo::Result<>();
	}


}
