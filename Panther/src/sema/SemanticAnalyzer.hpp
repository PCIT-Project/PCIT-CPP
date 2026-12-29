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


namespace pcit::panther{


	class SemanticAnalyzer{
		public:
			[[nodiscard]] static auto create(Context& context, SymbolProc::ID symbol_proc_id)
			-> SemanticAnalyzer {
				SymbolProc& symbol_proc = context.symbol_proc_manager.getSymbolProc(symbol_proc_id);
				Source& source = context.getSourceManager()[symbol_proc.getSourceID()];

				if(symbol_proc.sema_scope_id.has_value() == false){
					symbol_proc.sema_scope_id = context.sema_buffer.getScopeManager().copyScope(*source.sema_scope_id);
				}

				sema::ScopeManager::Scope& scope = context.sema_buffer.getScopeManager().getScope(
					*symbol_proc.sema_scope_id
				);

				return SemanticAnalyzer(context, source, symbol_proc, scope);
			}

			~SemanticAnalyzer() = default;

			auto analyze() -> void;


			[[nodiscard]] auto genericValueToSemaExpr(
				const core::GenericValue& value,
				TypeInfo::ID target_type_id,
				evo::ArrayProxy<ContextComptimeContext::PtrArgData> comptime_ptr_arg_datas,
				bool is_manual_lifetime,
				Diagnostic::Location location
			) -> evo::Result<sema::Expr>;


		private:
			enum class Result{
				SUCCESS,
				ERROR,
				RECOVERABLE_ERROR,
				ERROR_NO_REPORT,
				NEED_TO_WAIT,
				NEED_TO_WAIT_BEFORE_NEXT_INSTR,
				SUSPEND,
			};


			///////////////////////////////////
			// instructions

			using Instruction = SymbolProc::Instruction;

			auto analyze_instr(const Instruction& instruction) -> Result;

			[[nodiscard]] auto instr_suspend_symbol_proc() -> Result;

			[[nodiscard]] auto instr_non_local_var_decl(const Instruction::NonLocalVarDecl& instr) -> Result;
			[[nodiscard]] auto instr_non_local_var_def(const Instruction::NonLocalVarDef& instr) -> Result;
			[[nodiscard]] auto instr_non_local_var_decl_def(const Instruction::NonLocalVarDeclDef& instr) -> Result;
			[[nodiscard]] auto instr_non_local_var_delete(const Instruction::NonLocalVarDelete& instr) -> Result;
			[[nodiscard]] auto instr_when_cond(const Instruction::WhenCond& instr) -> Result;
			[[nodiscard]] auto instr_alias(const Instruction::Alias& instr) -> Result;
			[[nodiscard]] auto instr_alias_template(const Instruction::AliasTemplate& instr) -> Result;

			template<bool IS_INSTANTIATION>
			[[nodiscard]] auto instr_struct_decl(const Instruction::StructDecl<IS_INSTANTIATION>& instr) -> Result;
			[[nodiscard]] auto instr_struct_def() -> Result;
			[[nodiscard]] auto instr_struct_created_sepcial_members_pir_if_needed() -> Result;
			[[nodiscard]] auto instr_template_struct_decl(const Instruction::TemplateStructDecl& instr) -> Result;
			[[nodiscard]] auto instr_template_struct_def() -> Result;
			[[nodiscard]] auto instr_union_decl(const Instruction::UnionDecl& instr) -> Result;
			[[nodiscard]] auto instr_union_add_fields(const Instruction::UnionAddFields& instr) -> Result;
			[[nodiscard]] auto instr_union_def() -> Result;
			[[nodiscard]] auto instr_enum_decl(const Instruction::EnumDecl& instr) -> Result;
			[[nodiscard]] auto instr_enum_add_enumerator(const Instruction::EnumAddEnumerator& instr) -> Result;
			[[nodiscard]] auto instr_enum_end_enumerators() -> Result;
			[[nodiscard]] auto instr_enum_def() -> Result;

			[[nodiscard]] auto instr_func_decl_extract_deducers(const Instruction::FuncDeclExtractDeducers& instr)
				-> Result;
			template<bool IS_INSTANTIATION>
			[[nodiscard]] auto instr_func_decl(const Instruction::FuncDecl<IS_INSTANTIATION>& instr) -> Result;
			[[nodiscard]] auto instr_func_extern(const Instruction::FuncExtern& instr) -> Result;
			[[nodiscard]] auto instr_func_delete_overload() -> Result;
			[[nodiscard]] auto instr_func_post_decl_checking_and_setup(
				const Instruction::FuncPostDeclCheckingAndSetup& instr
			) -> Result;
			[[nodiscard]] auto instr_func_body_setup(const Instruction::FuncBodySetup& instr) -> Result;
			[[nodiscard]] auto instr_func_def(const Instruction::FuncDef& instr) -> Result;
			[[nodiscard]] auto instr_func_prepare_comptime_pir_if_needed(
				const Instruction::FuncPrepareComptimePIRIfNeeded& instr
			) -> Result;
			[[nodiscard]] auto instr_func_comptime_pir_ready_if_needed() -> Result;
			[[nodiscard]] auto instr_func_rt_diff(const Instruction::FuncRTDiff& instr) -> Result;

			[[nodiscard]] auto instr_template_func_begin(const Instruction::TemplateFuncBegin& instr) -> Result;
			[[nodiscard]] auto instr_template_func_set_param_is_deducer(
				const Instruction::TemplateFuncSetParamIsDeducer& instr
			) -> Result;
			[[nodiscard]] auto instr_template_func_end(const Instruction::TemplateFuncEnd& instr) -> Result;
			[[nodiscard]] auto instr_deleted_special_method(const Instruction::DeletedSpecialMethod& instr) -> Result;

			[[nodiscard]] auto instr_interface_prepare(const Instruction::InterfacePrepare& instr) -> Result;
			[[nodiscard]] auto instr_func_alias_def(const Instruction::FuncAliasDef& instr) -> Result;
			[[nodiscard]] auto instr_interface_decl() -> Result;
			[[nodiscard]] auto instr_interface_def() -> Result;
			[[nodiscard]] auto instr_interface_func_def(const Instruction::InterfaceFuncDef& instr) -> Result;
			[[nodiscard]] auto instr_deleted_type(const Instruction::DeletedType& instr) -> Result;
			[[nodiscard]] auto instr_interface_impl_decl(const Instruction::InterfaceImplDecl& instr) -> Result;
			[[nodiscard]] auto instr_interface_in_def_impl_decl(const Instruction::InterfaceInDefImplDecl& instr)
				-> Result;
			[[nodiscard]] auto instr_interface_deducer_impl_instantiation_decl(
				const Instruction::InterfaceDeducerImplInstantiationDecl& instr
			) -> Result;
			[[nodiscard]] auto instr_interface_impl_method_lookup(const Instruction::InterfaceImplMethodLookup& instr)
				-> Result;
			[[nodiscard]] auto instr_interface_in_def_impl_method(const Instruction::InterfaceInDefImplMethod& instr)
				-> Result;
			[[nodiscard]] auto instr_interface_impl_def(const Instruction::InterfaceImplDef& instr) -> Result;
			[[nodiscard]] auto instr_interface_impl_comptime_pir() -> Result;
			[[nodiscard]] auto instr_interface_member(const Instruction::InterfaceMember& instr) -> Result;



			[[nodiscard]] auto instr_local_var(const Instruction::LocalVar& instr) -> Result;
			[[nodiscard]] auto instr_local_func_alias(const Instruction::LocalFuncAlias& instr) -> Result;
			[[nodiscard]] auto instr_local_alias(const Instruction::LocalAlias& instr) -> Result;
			[[nodiscard]] auto instr_return(const Instruction::Return& instr) -> Result;
			[[nodiscard]] auto instr_labeled_return(const Instruction::LabeledReturn& instr) -> Result;
			[[nodiscard]] auto instr_error(const Instruction::Error& instr) -> Result;
			[[nodiscard]] auto instr_unreachable(const Instruction::Unreachable& instr) -> Result;
			[[nodiscard]] auto instr_break(const Instruction::Break& instr) -> Result;
			[[nodiscard]] auto instr_continue(const Instruction::Continue& instr) -> Result;
			[[nodiscard]] auto instr_delete(const Instruction::Delete& instr) -> Result;
			[[nodiscard]] auto instr_begin_cond(const Instruction::BeginCond& instr) -> Result;
			[[nodiscard]] auto instr_begin_cond_set(const Instruction::BeginCondSet& instr) -> Result;
			[[nodiscard]] auto instr_cond_no_else() -> Result;
			[[nodiscard]] auto instr_cond_else() -> Result;
			[[nodiscard]] auto instr_end_cond() -> Result;
			[[nodiscard]] auto instr_end_cond_set(const Instruction::EndCondSet& instr) -> Result;
			[[nodiscard]] auto instr_begin_local_when_cond(const Instruction::BeginLocalWhenCond& instr) -> Result;
			[[nodiscard]] auto instr_end_local_when_cond(const Instruction::EndLocalWhenCond& instr) -> Result;
			[[nodiscard]] auto instr_begin_local_when_switch(const Instruction::BeginLocalWhenSwitch& instr) -> Result;
			[[nodiscard]] auto instr_end_local_when_switch(const Instruction::EndLocalWhenSwitch& instr) -> Result;
			[[nodiscard]] auto instr_begin_while(const Instruction::BeginWhile& instr) -> Result;
			[[nodiscard]] auto instr_end_while(const Instruction::EndWhile& instr) -> Result;
			[[nodiscard]] auto instr_begin_for(const Instruction::BeginFor& instr) -> Result;
			[[nodiscard]] auto instr_end_for(const Instruction::EndFor& instr) -> Result;
			[[nodiscard]] auto instr_end_for_else(const Instruction::EndForElse& instr) -> Result;
			[[nodiscard]] auto instr_begin_for_unroll(const Instruction::BeginForUnroll& instr) -> Result;
			[[nodiscard]] auto instr_for_unroll_cond(const Instruction::ForUnrollCond& instr) -> Result;
			[[nodiscard]] auto instr_for_unroll_continue(const Instruction::ForUnrollContinue& instr) -> Result;
			[[nodiscard]] auto instr_end_for_unroll_else(const Instruction::EndForUnrollElse& instr) -> Result;
			[[nodiscard]] auto instr_begin_switch(const Instruction::BeginSwitch& instr) -> Result;
			[[nodiscard]] auto instr_begin_case(const Instruction::BeginCase& instr) -> Result;
			[[nodiscard]] auto instr_end_case() -> Result;
			[[nodiscard]] auto instr_end_switch(const Instruction::EndSwitch& instr) -> Result;
			[[nodiscard]] auto instr_when_switch(const Instruction::WhenSwitch& instr) -> Result;
			[[nodiscard]] auto instr_begin_defer(const Instruction::BeginDefer& instr) -> Result;
			[[nodiscard]] auto instr_end_defer(const Instruction::EndDefer& instr) -> Result;
			[[nodiscard]] auto instr_begin_stmt_block(const Instruction::BeginStmtBlock& instr) -> Result;
			[[nodiscard]] auto instr_end_stmt_block(const Instruction::EndStmtBlock& instr) -> Result;
			[[nodiscard]] auto instr_func_call(const Instruction::FuncCall& instr) -> Result;
			[[nodiscard]] auto instr_assignment(const Instruction::Assignment& instr) -> Result;
			[[nodiscard]] auto instr_assignment_new(const Instruction::AssignmentNew& instr) -> Result;
			[[nodiscard]] auto instr_assignment_copy(const Instruction::AssignmentCopy& instr) -> Result;
			[[nodiscard]] auto instr_assignment_move(const Instruction::AssignmentMove& instr) -> Result;
			[[nodiscard]] auto instr_assignment_forward(const Instruction::AssignmentForward& instr) -> Result;
			[[nodiscard]] auto instr_multi_assign(const Instruction::MultiAssign& instr) -> Result;
			[[nodiscard]] auto instr_discarding_assignment(const Instruction::DiscardingAssignment& instr) -> Result;
			[[nodiscard]] auto instr_try_else_begin(const Instruction::TryElseBegin& instr) -> Result;
			[[nodiscard]] auto instr_try_else_end(const Instruction::TryElseEnd& instr) -> Result;
			[[nodiscard]] auto instr_begin_unsafe(const Instruction::BeginUnsafe& instr) -> Result;
			[[nodiscard]] auto instr_end_unsafe() -> Result;
			[[nodiscard]] auto instr_asm_stmt(const Instruction::AsmStmt& instr) -> Result;


			[[nodiscard]] auto instr_type_to_term(const Instruction::TypeToTerm& instr) -> Result;
			[[nodiscard]] auto instr_require_this_def() -> Result;
			[[nodiscard]] auto instr_wait_on_sub_symbol_proc_decl(const Instruction::WaitOnSubSymbolProcDecl& instr)
				-> Result;
			[[nodiscard]] auto instr_wait_on_sub_symbol_proc_def(const Instruction::WaitOnSubSymbolProcDef& instr)
				-> Result;

			template<bool IS_COMPTIME, bool ERRORS>
			[[nodiscard]] auto instr_func_call_expr(const Instruction::FuncCallExpr<IS_COMPTIME, ERRORS>& instr)
				-> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto builtin_type_method_call(
				const TermInfo& target_term_info,
				evo::SmallVector<sema::Expr>&& args,
				SymbolProc::TermInfoID output,
				const AST::FuncCall& ast_func_call
			) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto interface_func_call(
				const TermInfo& target_term_info,
				evo::SmallVector<sema::Expr>&& args,
				sema::Func::ID selected_func_call_id,
				SymbolProc::TermInfoID output
			) -> Result;

			[[nodiscard]] auto instr_comptime_func_call_run(const Instruction::ComptimeFuncCallRun& instr) -> Result;

			template<Instruction::Language LANGUAGE>
			[[nodiscard]] auto instr_import(const Instruction::Import<LANGUAGE>& instr) -> Result;

			[[nodiscard]] auto instr_is_macro_defined(const Instruction::IsMacroDefined& instr) -> Result;
			[[nodiscard]] auto instr_make_init_ptr(const Instruction::MakeInitPtr& instr) -> Result;
			[[nodiscard]] auto instr_comptime_error(const Instruction::ComptimeError& instr) -> Result;
			[[nodiscard]] auto instr_comptime_assert(const Instruction::ComptimeAssert& instr) -> Result;
			[[nodiscard]] auto instr_set_module_name(const Instruction::SetModuleName& instr) -> Result;

			[[nodiscard]] auto instr_template_intrinsic_func_call(const Instruction::TemplateIntrinsicFuncCall& instr)
				-> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_template_intrinsic_func_call_expr(
				const Instruction::TemplateIntrinsicFuncCallExpr<IS_COMPTIME>& instr
			) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_indexer(const Instruction::Indexer<IS_COMPTIME>& instr) -> Result;

			[[nodiscard]] auto instr_templated_term(const Instruction::TemplatedTerm& instr) -> Result;

			template<bool WAIT_FOR_DEF>
			[[nodiscard]] auto instr_templated_term_wait(const Instruction::TemplatedTermWait<WAIT_FOR_DEF>& instr)
				-> Result;

			[[nodiscard]] auto instr_push_template_decl_instantiation_types_scope() -> Result;
			[[nodiscard]] auto instr_pop_template_decl_instantiation_types_scope() -> Result;
			[[nodiscard]] auto instr_add_template_decl_instantiation_type(
				const Instruction::AddTemplateDeclInstantiationType& instr
			) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_copy(const Instruction::Copy<IS_COMPTIME>& instr) -> Result;

			[[nodiscard]] auto instr_move(const Instruction::Move& instr) -> Result;
			[[nodiscard]] auto instr_forward(const Instruction::Forward& instr) -> Result;
			[[nodiscard]] auto instr_addr_of(const Instruction::AddrOf& instr) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_prefix_negate(const Instruction::PrefixNegate<IS_COMPTIME>& instr) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_prefix_not(const Instruction::PrefixNot<IS_COMPTIME>& instr) -> Result;
			
			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_prefix_bitwise_not(const Instruction::PrefixBitwiseNot<IS_COMPTIME>& instr)
				-> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_deref(const Instruction::Deref<IS_COMPTIME>& instr) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_unwrap(const Instruction::Unwrap<IS_COMPTIME>& instr) -> Result;

			[[nodiscard]] auto instr_pack_expansion(const Instruction::PackExpansion& instr) -> Result;


			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_new(const Instruction::New<IS_COMPTIME>& instr) -> Result;

			[[nodiscard]] auto instr_comptime_default_new_run(const Instruction::ComptimeDefaultNewRun& instr)
				-> Result;
			[[nodiscard]] auto instr_comptime_default_new_run_impl(TypeInfo::ID type_id, const AST::Node ast_new_node)
				-> evo::Expected<sema::Expr, Result>;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_array_init_new(const Instruction::ArrayInitNew<IS_COMPTIME>& instr) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_designated_init_new(const Instruction::DesignatedInitNew<IS_COMPTIME>& instr)
				-> Result;

			[[nodiscard]] auto instr_begin_try_else_expr(const Instruction::BeginTryElseExpr& instr) -> Result;
			[[nodiscard]] auto instr_end_try_else_expr(const Instruction::EndTryElseExpr& instr) -> Result;
			[[nodiscard]] auto instr_prepare_try_handler(const Instruction::PrepareTryHandler& instr) -> Result;
			[[nodiscard]] auto instr_try_catch_expr(const Instruction::TryCatchExpr& instr) -> Result;
			[[nodiscard]] auto instr_begin_unsafe_expr(const Instruction::BeginUnsafeExpr& instr) -> Result;
			[[nodiscard]] auto instr_end_unsafe_expr() -> Result;
			[[nodiscard]] auto instr_asm_expr(const Instruction::AsmExpr& instr) -> Result;
			[[nodiscard]] auto instr_begin_expr_block(const Instruction::BeginExprBlock& instr) -> Result;
			[[nodiscard]] auto instr_end_expr_block(const Instruction::EndExprBlock& instr) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_expr_as(const Instruction::As<IS_COMPTIME>& instr) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_expr_or_else(const Instruction::OrElse<IS_COMPTIME>& instr) -> Result;

			// return nullopt to type has no interface maps 
			template<bool IS_COMPTIME>
			[[nodiscard]] auto operator_as_check_interface_map(
				TermInfo& from_expr,
				const TypeInfo::ID from_type_id,
				const TypeInfo::ID to_type_id,
				SymbolProc::TermInfoID output_id,
				const AST::Infix& ast_infix
			) -> std::optional<Result>;


			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_optional_null_check(const Instruction::OptionalNullCheck<IS_COMPTIME>& instr)
				-> Result;			

			template<bool IS_COMPTIME, Instruction::MathInfixKind MATH_INFIX_KIND>
			[[nodiscard]] auto instr_expr_math_infix(const Instruction::MathInfix<IS_COMPTIME, MATH_INFIX_KIND>& instr)
				-> Result;

			[[nodiscard]] auto instr_array_concat(const Instruction::ArrayConcat& instr) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto instr_accessor(const Instruction::Accessor<IS_COMPTIME>& instr) -> Result;

			[[nodiscard]] auto instr_primitive_type(const Instruction::PrimitiveType& instr) -> Result;
			[[nodiscard]] auto instr_primitive_type_term(const Instruction::PrimitiveTypeTerm& instr) -> Result;
			[[nodiscard]] auto instr_array_type(const Instruction::ArrayType& instr) -> Result;
			[[nodiscard]] auto instr_array_ref(const Instruction::ArrayRef& instr) -> Result;
			[[nodiscard]] auto instr_func_type(const Instruction::FuncType& instr) -> Result;
			[[nodiscard]] auto instr_interface_map(const Instruction::InterfaceMap& instr) -> Result;
			[[nodiscard]] auto instr_type_id_converter(const Instruction::TypeIDConverter& instr) -> Result;
			[[nodiscard]] auto instr_qualified_type(const Instruction::QualifiedType& instr) -> Result;
			[[nodiscard]] auto instr_qualified_type_term(const Instruction::QualifiedTypeTerm& instr) -> Result;
			[[nodiscard]] auto instr_base_type_ident(const Instruction::BaseTypeIdent& instr) -> Result;

			template<bool NEEDS_DEF>
			[[nodiscard]] auto instr_ident(const Instruction::Ident<NEEDS_DEF>& instr) -> Result;

			[[nodiscard]] auto instr_intrinsic(const Instruction::Intrinsic& instr) -> Result;

			template<bool NEEDS_DEF>
			[[nodiscard]] auto instr_type_this(const Instruction::TypeThis<NEEDS_DEF>& instr) -> Result;

			[[nodiscard]] auto instr_literal(const Instruction::Literal& instr) -> Result;
			[[nodiscard]] auto instr_uninit(const Instruction::Uninit& instr) -> Result;
			[[nodiscard]] auto instr_zeroinit(const Instruction::Zeroinit& instr) -> Result;
			[[nodiscard]] auto instr_this(const Instruction::This& instr) -> Result;
			[[nodiscard]] auto instr_type_deducer(const Instruction::TypeDeducer& instr) -> Result;
			[[nodiscard]] auto instr_expr_deducer(const Instruction::ExprDeducer& instr) -> Result;



			///////////////////////////////////
			// accessors

			template<bool IS_COMPTIME>
			[[nodiscard]] auto module_accessor(
				const Instruction::Accessor<IS_COMPTIME>& instr,
				std::string_view rhs_ident_str,
				const TermInfo& lhs
			) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto c_family_module_accessor(
				const Instruction::Accessor<IS_COMPTIME>& instr,
				std::string_view rhs_ident_str,
				const TermInfo& lhs
			) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto type_accessor(
				const Instruction::Accessor<IS_COMPTIME>& instr,
				std::string_view rhs_ident_str,
				const TermInfo& lhs
			) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto builtin_module_accessor(
				const Instruction::Accessor<IS_COMPTIME>& instr,
				std::string_view rhs_ident_str,
				const TermInfo& lhs
			) -> Result;


			template<bool IS_COMPTIME>
			[[nodiscard]] auto template_struct_accessor(
				const Instruction::Accessor<IS_COMPTIME>& instr,
				std::string_view rhs_ident_str,
				BaseType::StructTemplate::ID lhs_struct_template_id
			) -> Result;


			enum class InterfaceMapKind{
				POLY,
				MAP,
				PTR_MAP,
			};
			template<bool IS_COMPTIME, InterfaceMapKind INTERFACE_MAP_KIND>
			[[nodiscard]] auto interface_accessor(
				const Instruction::Accessor<IS_COMPTIME>& instr,
				std::string_view rhs_ident_str,
				const TermInfo& lhs,
				TypeInfo::ID decayed_lhs_type_id,
				const TypeInfo& decayed_lhs_type
			) -> Result;



			template<bool IS_COMPTIME, InterfaceMapKind INTERFACE_MAP_KIND>
			[[nodiscard]] auto interface_accessor_of_member(
				const Instruction::Accessor<IS_COMPTIME>& instr,
				const TermInfo& lhs,
				BaseType::Interface::ID interface_id,
				const BaseType::Interface::InterfaceMember& member,
				size_t accessor_index,
				std::optional<TypeInfo::ID> impl_instantiation_type_id,
				bool is_mut,
				bool is_polymorphic
			) -> Result;


			template<bool IS_COMPTIME>
			[[nodiscard]] auto optional_accessor(
				const Instruction::Accessor<IS_COMPTIME>& instr,
				std::string_view rhs_ident_str,
				const TermInfo& lhs,
				TypeInfo::ID decayed_lhs_type_id,
				const TypeInfo& decayed_lhs_type,
				bool is_pointer
			) -> Result;


			template<bool IS_COMPTIME>
			[[nodiscard]] auto struct_accessor(
				const Instruction::Accessor<IS_COMPTIME>& instr,
				std::string_view rhs_ident_str,
				const TermInfo& lhs,
				TypeInfo::ID decayed_lhs_type_id,
				const TypeInfo& decayed_lhs_type,
				bool is_pointer
			) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto union_accessor(
				const Instruction::Accessor<IS_COMPTIME>& instr,
				std::string_view rhs_ident_str,
				const TermInfo& lhs,
				TypeInfo::ID decayed_lhs_type_id,
				const TypeInfo& decayed_lhs_type,
				bool is_pointer
			) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto enum_accessor(
				const Instruction::Accessor<IS_COMPTIME>& instr,
				std::string_view rhs_ident_str,
				const TermInfo& lhs,
				TypeInfo::ID decayed_lhs_type_id,
				const TypeInfo& decayed_lhs_type,
				bool is_pointer
			) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto array_accessor(
				const Instruction::Accessor<IS_COMPTIME>& instr,
				std::string_view rhs_ident_str,
				const TermInfo& lhs,
				TypeInfo::ID decayed_lhs_type_id,
				const TypeInfo& decayed_lhs_type,
				bool is_pointer
			) -> Result;

			template<bool IS_COMPTIME>
			[[nodiscard]] auto array_ref_accessor(
				const Instruction::Accessor<IS_COMPTIME>& instr,
				std::string_view rhs_ident_str,
				const TermInfo& lhs,
				TypeInfo::ID decayed_lhs_type_id,
				const TypeInfo& decayed_lhs_type,
				bool is_pointer
			) -> Result;


			///////////////////////////////////
			// scope

			[[nodiscard]] auto get_current_scope_level() const -> sema::ScopeLevel&;
			[[nodiscard]] auto push_scope_level(sema::StmtBlock* stmt_block = nullptr) -> void;
			[[nodiscard]] auto push_scope_level(
				sema::StmtBlock& stmt_block, Token::ID label, sema::ScopeLevel::LabelNode label_node
			) -> void;
			[[nodiscard]] auto push_scope_level(sema::StmtBlock* stmt_block, const auto& encapsulating_symbol_id)
				-> void;

			enum class PopScopeLevelKind{
				LABEL_TERMINATE,
				NORMAL,
				SYMBOL_END,
			};
			template<PopScopeLevelKind POP_SCOPE_LEVEL_KIND = PopScopeLevelKind::NORMAL>
			[[nodiscard]] auto pop_scope_level() -> evo::Result<>;

			[[nodiscard]] auto check_backwards_loop_jump(
				size_t jump_target_scope_level_index, Diagnostic::Location&& location
			) -> evo::Result<>;


			[[nodiscard]] auto currently_in_loop() const -> bool;


			enum class SpecialMemberKind{
				DELETE,
				COPY_INIT,
				COPY_ASSIGN,
				MOVE_INIT,
				MOVE_ASSIGN,
			};
			template<SpecialMemberKind SPECIAL_MEMBER_KIND, bool CHECK_VALIDITY>
			[[nodiscard]] auto get_special_member_call_dependents(
				TypeInfo::ID type_info_id,
				TermInfo::ValueCategory value_category,
				std::unordered_set<sema::Func::ID>& dependent_funcs,
				const auto& location
			) -> evo::Result<>;

			template<SpecialMemberKind SPECIAL_MEMBER_KIND, bool CHECK_VALIDITY>
			[[nodiscard]] auto get_special_member_call_dependents(
				const TermInfo& term_info,
				std::unordered_set<sema::Func::ID>& dependent_funcs,
				const auto& location
			) -> evo::Result<> {
				return this->get_special_member_call_dependents<SPECIAL_MEMBER_KIND, CHECK_VALIDITY>(
					term_info.type_id.as<TypeInfo::ID>(),
					term_info.value_category,
					dependent_funcs,
					location
				);
			}


			[[nodiscard]] auto currently_in_unsafe() const -> bool;


			[[nodiscard]] auto currently_in_func() const -> bool;

			[[nodiscard]] auto get_current_func() -> sema::Func&;
			[[nodiscard]] auto get_current_func() const -> const sema::Func&;


			struct FuncScopeValueStage{
				enum class Value : uint32_t{
					COMPTIME = 0,
					BOTH     = 1,
					RUNTIME  = 2,
				};
				using enum class Value;

				FuncScopeValueStage(Value value) : _value(value) {}

				[[nodiscard]] operator Value() const { return this->_value; }

				[[nodiscard]] auto requiresComptime() const -> bool { return this->_value <= Value::BOTH; }
				[[nodiscard]] auto requiresRuntime()  const -> bool { return this->_value >= Value::BOTH; }

				private:
					Value _value;
			};
			[[nodiscard]] auto func_scope_current_value_stage() const -> FuncScopeValueStage;


			auto end_sub_scopes(Diagnostic::Location&& location) -> evo::Result<>;

			auto end_sub_scopes(const Diagnostic::Location& location) -> evo::Result<> {
				return this->end_sub_scopes(evo::copy(location));
			}



			//////////////////
			// lifetime states

			auto add_ident_lifetime_state(
				sema::ScopeLevel::LifetimeStateID lifetime_state_id, sema::ScopeLevel::LifetimeState lifetime_state
			) -> void;

			[[nodiscard]] auto get_ident_lifetime_state(sema::ScopeLevel::LifetimeStateID lifetime_state_id)
				const -> TermInfo::LifetimeState;

			[[nodiscard]] auto ident_lifetime_state_is_uninit_with_default(
				sema::ScopeLevel::LifetimeStateID lifetime_state_id
			) const -> bool;

			auto set_ident_lifetime_state(
				sema::ScopeLevel::LifetimeStateID lifetime_state_id, sema::ScopeLevel::LifetimeState lifetime_state
			) -> void;

			auto set_ident_lifetime_state_if_needed(
				sema::Expr target, sema::ScopeLevel::LifetimeState lifetime_state, Diagnostic::Location location
			) -> evo::Result<>;
			auto set_ident_lifetime_state_if_needed(
				sema::Expr target, sema::ScopeLevel::LifetimeState lifetime_state, const auto& location
			) -> evo::Result<> {
				return this->set_ident_lifetime_state_if_needed(target, lifetime_state, this->get_location(location));
			}


			[[nodiscard]] auto set_assigment_lifetime_state(const TermInfo& lhs, const AST::Infix& ast_infix)
				-> evo::Result<>;


			[[nodiscard]] auto check_lifetime_state_of_values_in_defer_for_scope_level(
				const sema::ScopeLevel& scope_level, Diagnostic::Location location
			) -> evo::Result<>;


			[[nodiscard]] auto num_uninit_members_of_constructor_output() const -> size_t;
			


			///////////////////////////////////T
			// misc

			[[nodiscard]] auto comptime_func_call(
				sema::Func::ID func_id, evo::ArrayProxy<sema::Expr> args, Diagnostic::Location location
			) -> evo::Result<sema::Expr>;


			[[nodiscard]] auto comptime_func_call_with_symbol_checking(
				sema::Func::ID func_id, evo::ArrayProxy<sema::Expr> args, Diagnostic::Location location
			) -> evo::Expected<sema::Expr, Result>;


			template<bool NEEDS_DEF>
			[[nodiscard]] auto lookup_ident_impl(Token::ID ident) -> evo::Expected<TermInfo, Result>;


			enum class ScopeAccessRequirement{
				NONE,
				PUB,
				NOT_PRIV,
			};
			enum class AnalyzeExprIdentInScopeLevelError{
				DOESNT_EXIST,
				NEEDS_TO_WAIT_ON_DEF,
				ERROR_EMITTED,
			};
			template<bool NEEDS_DEF, ScopeAccessRequirement SCOPE_ACCESS_REQUIREMENT>
			[[nodiscard]] auto analyze_expr_ident_in_scope_level(
				const Token::ID& ident,
				std::string_view ident_str,
				const sema::ScopeLevel& scope_level,
				bool variables_in_scope,
				bool is_global_scope,
				const Source* source_module // optional
			) -> evo::Expected<TermInfo, AnalyzeExprIdentInScopeLevelError>;




			enum class WaitOnSymbolProcResult{
				NOT_FOUND,
				CIRCULAR_DEP_DETECTED,
				EXISTS_BUT_ERRORED,
				ERROR_PASSED_BY_WHEN_COND,
				IS_TEMPLATE_SUB_SYMBOL,
				NEED_TO_WAIT,
				SEMAS_READY,
			};

			template<bool NEEDS_DEF>
			[[nodiscard]] auto wait_on_symbol_proc(
				evo::ArrayProxy<const SymbolProc::Namespace*> symbol_proc_namespaces, std::string_view ident_str
			) -> WaitOnSymbolProcResult;


			auto wait_on_symbol_proc_emit_error(WaitOnSymbolProcResult result, const auto& ident, std::string&& msg)
				-> void;


			[[nodiscard]] auto wait_on_type_def(TypeInfo::ID type_id) -> SymbolProc::WaitOnResult;

			[[nodiscard]] auto unsuspend_template_func_if_needed(
				const sema::TemplatedFunc::InstantiationInfo& instantiation_info,
				std::string_view func_type_str, // "Selected _____ overload has the `#priv` attribute...";
				Diagnostic::Location location
			) -> evo::Result<>;


			auto set_waiting_for_is_done(SymbolProc::ID target_id, SymbolProc::ID done_id) -> void;



			[[nodiscard]] auto create_addr_of_expr(sema::Expr expr) -> sema::Expr;

			[[nodiscard]] auto expand_func_call_args(evo::ArrayProxy<SymbolProc::TermInfoID> args)
				-> evo::SmallVector<SymbolProc::TermInfoID>;

			struct SelectFuncOverloadFuncInfo{
				struct IntrinsicFlag{};
				struct BuiltinTypeMethodFlag{};
				struct FuncPtrFlag{};
				using FuncID = evo::Variant<
					IntrinsicFlag,
					BuiltinTypeMethodFlag,
					FuncPtrFlag,
					sema::Func::ID,
					sema::TemplatedFunc::InstantiationInfo
				>;

				FuncID func_id;
				const BaseType::Function& func_type;
			};

			struct SelectFuncOverloadArgInfo{
				TermInfo& term_info;
				AST::Node ast_node;
				std::optional<Token::ID> label;
			};

			[[nodiscard]] auto select_func_overload(
				evo::ArrayProxy<SelectFuncOverloadFuncInfo> func_infos,
				std::span<SelectFuncOverloadArgInfo> arg_infos,
				const auto& call_node,
				bool is_member_call,
				bool is_comptime,
				evo::SmallVector<Diagnostic::Info>&& instantiation_error_infos
			) -> evo::Expected<size_t, Result>; // returns index of selected overload


			[[nodiscard]] auto select_matching_interface_impl_function(
				SymbolProc::InterfaceImplInfo& info,
				sema::Func::ID target_method_id,
				size_t method_init_i,
				const AST::InterfaceImpl::Method& method_init
			) -> evo::Expected<size_t, Result>; // returns index of selected overload


			[[nodiscard]] auto select_matching_interface_impl_function(
				SymbolProc::InterfaceImplInfo& info,
				sema::TemplatedFunc::ID target_method_id,
				size_t method_init_i,
				const AST::InterfaceImpl::Method& method_init
			) -> evo::Expected<size_t, Result>; // returns index of selected overload



			struct FuncCallImplData{
				std::optional<sema::Func::ID> selected_func_id; // nullopt if is intrinsic/builtin-type method
				const sema::Func* selected_func; // nullptr if is intrinsic/builtin-type method
				const BaseType::Function& selected_func_type;

				[[nodiscard]] auto is_src_func() const -> bool { return this->selected_func_id.has_value(); }
			};
			template<bool IS_COMPTIME, bool ERRORS>
			[[nodiscard]] auto func_call_impl(
				const AST::FuncCall& func_call,
				const TermInfo& target_term_info,
				evo::ArrayProxy<SymbolProc::TermInfoID> args,
				evo::ArrayProxy<SymbolProc::TermInfoID> template_args
			) -> evo::Expected<FuncCallImplData, Result>;

			struct TemplateOverloadMatchFail{
				using Handled = std::monostate;
				struct TooFewTemplateArgs{ size_t min_num; size_t got_num; bool accepts_different_nums; };
				struct TooManyTemplateArgs{ size_t max_num; size_t got_num; bool accepts_different_nums; };
				struct TemplateArgWrongKind{ size_t arg_index; bool supposed_to_be_expr; };
				struct TemplateWrongExprType{
					size_t arg_index; TypeInfo::ID expected_type_id; SymbolProc::TermInfoID got_term_id;
				};
				struct TooFewArgs{ size_t min_num; size_t got_num; bool accepts_different_nums; };
				struct TooManyArgs{ size_t max_num; size_t got_num; bool accepts_different_nums; };
				struct CantDeduceArgType{ size_t arg_index; };
				struct CantDeduceDefaultArgType{ size_t param_index; };


				using Reason = evo::Variant<
					Handled,
					TooFewTemplateArgs,
					TooManyTemplateArgs,
					TemplateArgWrongKind,
					TemplateWrongExprType,
					TooFewArgs,
					TooManyArgs,
					CantDeduceArgType,
					CantDeduceDefaultArgType
				>;

				Reason reason;
			};

			[[nodiscard]] auto get_select_func_overload_func_info_for_template(
				sema::TemplatedFunc::ID func_id,
				evo::ArrayProxy<SymbolProc::TermInfoID> arg_ids,
				evo::ArrayProxy<SymbolProc::TermInfoID> template_args,
				bool is_member_call,
				Diagnostic::Location location
			) -> evo::Expected<sema::TemplatedFunc::InstantiationInfo, TemplateOverloadMatchFail>;

			[[nodiscard]] auto get_select_func_overload_func_info_for_template(
				sema::TemplatedFunc::ID func_id,
				evo::ArrayProxy<const TermInfo*> args,
				evo::ArrayProxy<SymbolProc::TermInfoID> template_args,
				bool is_member_call,
				Diagnostic::Location location
			) -> evo::Expected<sema::TemplatedFunc::InstantiationInfo, TemplateOverloadMatchFail>;


				
			[[nodiscard]] auto handle_results_of_get_select_func_overload_func_info_for_template(
				evo::ArrayProxy<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>> overloads, // empty if builtin
				evo::SmallVector<SelectFuncOverloadFuncInfo>& func_infos,
				evo::ArrayProxy<sema::TemplatedFunc::InstantiationInfo> instantiation_infos,
				evo::ArrayProxy<std::optional<TemplateOverloadMatchFail>> template_overload_match_infos,
				evo::ArrayProxy<SymbolProc::TermInfoID> arg_ids,
				std::optional<AST::Node> func_call_target, // not needed if `new`
				evo::ArrayProxy<AST::FuncCall::Arg> ast_args, // empty if is implicit conversion `new`
				Diagnostic::Location location
			) -> evo::Expected<evo::SmallVector<Diagnostic::Info>, Result>;

			[[nodiscard]] auto handle_results_of_get_select_func_overload_func_info_for_template(
				evo::ArrayProxy<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>> overloads, // empty if builtin
				evo::SmallVector<SelectFuncOverloadFuncInfo>& func_infos,
				evo::ArrayProxy<sema::TemplatedFunc::InstantiationInfo> instantiation_infos,
				evo::ArrayProxy<std::optional<TemplateOverloadMatchFail>> template_overload_match_infos,
				evo::ArrayProxy<const TermInfo*> args,
				std::optional<AST::Node> func_call_target, // not needed if `new`
				evo::ArrayProxy<AST::FuncCall::Arg> ast_args, // empty if is implicit conversion `new`
				Diagnostic::Location location
			) -> evo::Expected<evo::SmallVector<Diagnostic::Info>, Result>;


			[[nodiscard]] auto type_is_valid_jump_switch_cond(TypeInfo::ID cond_type_id, const auto& ast_switch_stmt)
				-> evo::Result<>;

			[[nodiscard]] auto check_switch_missing_values_and_unneeded_else(
				BaseType::ID cond_base_type,
				const std::unordered_set<core::GenericValue>& used_values,
				std::optional<size_t> else_index,
				bool switch_kind_is_complete,
				const auto& ast_switch_stmt
			) -> evo::Result<>;



			[[nodiscard]] auto resolve_template_decl_instantiation_type(
				TypeInfo::ID type_id,
				const AST::Type& ast_type,
				const Source& decl_source
			) -> evo::Result<TypeInfo::VoidableID>;




			[[nodiscard]] auto get_package() const -> const Source::Package&;



			// success of returned expected is the generated type (or nullopt if interface doesn't match) 
			// error of returned expected should just be the returned Result of the current instruction
			[[nodiscard]] auto type_implements_interface(
				BaseType::Interface& interface_type, TypeInfo::ID target_type_id, Diagnostic::Location location
			) -> evo::Expected<bool, Result>;



			struct DeducerMatchOutput{
				struct DeducedTerm{
					struct Expr{
						TypeInfo::ID type_id;
						sema::Expr expr;
					};

					evo::Variant<TypeInfo::VoidableID, Expr> value;
					Token::ID tokenID;
				};

				enum class Outcome{
					MATCH,
					MATCH_WITH_IMPLICIT_CONVERT,
					NO_MATCH,
					RESULT,
				};

				DeducerMatchOutput(
					evo::SmallVector<DeducedTerm>&& deduced_terms,
					TypeInfo::ID resultant_type_id,
					bool requires_implicit_conversion
				) :
					_result(),
					_deduced_terms(std::move(deduced_terms)),
					_resultant_type_id(resultant_type_id),
					_outcome(requires_implicit_conversion ? Outcome::MATCH_WITH_IMPLICIT_CONVERT : Outcome::MATCH)
				{}

				DeducerMatchOutput(evo::ResultError_t) :
					_result(),
					_deduced_terms(),
					_resultant_type_id(),
					_outcome(Outcome::NO_MATCH)
				{}

				DeducerMatchOutput(Result result) :
					_result(result),
					_deduced_terms(),
					_resultant_type_id(),
					_outcome(Outcome::RESULT)
				{}

				[[nodiscard]] auto outcome() const -> Outcome { return this->_outcome; }

				[[nodiscard]] auto result() const -> Result {
					evo::debugAssert(this->outcome() == Outcome::RESULT, "Incorrect outcome");
					return *this->_result;
				}

				[[nodiscard]] auto deducedTerms() const& -> evo::ArrayProxy<DeducedTerm> {
					evo::debugAssert(
						this->outcome() == Outcome::MATCH || this->outcome() == Outcome::MATCH_WITH_IMPLICIT_CONVERT,
						"Incorrect outcome"
					);
					return this->_deduced_terms;
				}

				[[nodiscard]] auto deducedTerms() & -> evo::SmallVector<DeducedTerm> {
					evo::debugAssert(
						this->outcome() == Outcome::MATCH || this->outcome() == Outcome::MATCH_WITH_IMPLICIT_CONVERT,
						"Incorrect outcome"
					);
					return this->_deduced_terms;
				}

				[[nodiscard]] auto deducedTerms() && -> evo::SmallVector<DeducedTerm>&& {
					evo::debugAssert(
						this->outcome() == Outcome::MATCH || this->outcome() == Outcome::MATCH_WITH_IMPLICIT_CONVERT,
						"Incorrect outcome"
					);
					return std::move(this->_deduced_terms);
				}

				[[nodiscard]] auto resultantTypeID() const -> TypeInfo::ID {
					evo::debugAssert(
						this->outcome() == Outcome::MATCH || this->outcome() == Outcome::MATCH_WITH_IMPLICIT_CONVERT,
						"Incorrect outcome"
					);
					return *this->_resultant_type_id;
				}

				private:
					std::optional<Result> _result;
					evo::SmallVector<DeducedTerm> _deduced_terms;
					std::optional<TypeInfo::ID> _resultant_type_id;
					Outcome _outcome;
			};

			[[nodiscard]] auto deducer_matches_and_extract(TypeInfo::ID deducer_id, TypeInfo::ID got_type_id)
				-> DeducerMatchOutput;

			[[nodiscard]] auto add_deduced_terms_to_scope(
				evo::ArrayProxy<DeducerMatchOutput::DeducedTerm> deduced_terms
			) -> evo::Result<>;


			[[nodiscard]] auto create_prefix_overload(
				const BaseType::Function& created_func_type,
				BaseType::Struct& current_struct,
				const AST::FuncDef& ast_func_def,
				sema::Func::ID created_func_id,
				sema::Func& created_func,
				bool is_commutative,
				bool is_swapped,
				const Token& name_token
			) -> evo::Result<>;

			[[nodiscard]] auto infix_overload_impl(
				const std::unordered_multimap<Token::Kind, sema::Func::ID>& infix_overloads,
				TermInfo& lhs,
				TermInfo& rhs,
				const AST::Infix& ast_infix
			) -> evo::Expected<sema::FuncCall::ID, Result>;

			[[nodiscard]] auto prefix_overload_impl(
				const std::unordered_multimap<Token::Kind, sema::Func::ID>& prefix_overloads,
				TermInfo& expr,
				const AST::Prefix& ast_prefix,
				SymbolProc::TermInfoID output
			) -> Result;

			[[nodiscard]] auto comptime_infix_math(
				Token::Kind op, sema::Expr lhs, sema::Expr rhs, std::optional<TypeInfo::ID> lhs_type
			) -> TermInfo;


			template<bool IS_COMPTIME>
			[[nodiscard]] auto union_designated_init_new(
				const Instruction::DesignatedInitNew<IS_COMPTIME>& instr,
				TypeInfo::ID target_type_info_id,
				BaseType::Union::ID union_id
			) -> Result;



			[[nodiscard]] auto impl_instr_interface_impl_def_non_deducer(const Instruction::InterfaceImplDef& instr)
				-> Result;
			[[nodiscard]] auto impl_instr_interface_impl_def_deducer() -> Result;


			///////////////////////////////////
			// attributes

			struct GlobalVarAttrs{
				bool is_private;
				bool is_global;
				bool is_export;
			};
			[[nodiscard]] auto analyze_global_var_attrs(
				const AST::VarDef& var_def, evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Expected<GlobalVarAttrs, Result>;


			struct VarAttrs{
				bool is_global;
				bool is_movable;
			};
			[[nodiscard]] auto analyze_var_attrs(
				const AST::VarDef& var_def, evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Result<VarAttrs>;


			struct FuncAliasAttrs{
				bool is_private;
			};
			[[nodiscard]] auto analyze_func_alias_attrs(
				const AST::FuncAliasDef& func_alias_def,
				evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Expected<FuncAliasAttrs, Result>;


			struct AliasAttrs{
				bool is_private;
				bool is_distinct;
			};
			[[nodiscard]] auto analyze_alias_attrs(
				const AST::AliasDef& alias_def, evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Expected<AliasAttrs, Result>;

			struct LocalAliasAttrs{
				bool is_distinct;
			};
			[[nodiscard]] auto analyze_local_alias_attrs(
				const AST::AliasDef& alias_def, evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Result<LocalAliasAttrs>;


			struct StructAttrs{
				bool is_private;
				bool is_ordered;
				bool is_packed;
				std::optional<uint32_t> alignment;
			};
			[[nodiscard]] auto analyze_struct_attrs(
				const AST::StructDef& struct_def, evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Expected<StructAttrs, Result>;


			struct UnionAttrs{
				bool is_private;
				bool is_untagged;
				bool is_manual_lifetime;
			};
			[[nodiscard]] auto analyze_union_attrs(
				const AST::UnionDef& union_def,
				evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Expected<UnionAttrs, Result>;


			struct EnumAttrs{
				bool is_private;
			};
			[[nodiscard]] auto analyze_enum_attrs(
				const AST::EnumDef& enum_def,
				evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Expected<EnumAttrs, Result>;


			struct FuncAttrs{
				bool is_private;
				bool is_comptime;
				bool is_runtime;
				bool is_rt_diff;
				bool is_unsafe;
				bool is_export;
				bool is_no_return;
				bool is_entry;
				bool is_commutative;
				bool is_swapped;
				bool is_implicit;
				bool is_naked;
				bool is_non_template_dependent;
				std::optional<uint32_t> call_conv; // pir::CallingConvention
			};
			[[nodiscard]] auto analyze_func_attrs(
				const AST::FuncDef& func_def, evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Expected<FuncAttrs, Result>;


			struct FuncTypeAttrs{
				bool is_runtime;
				bool is_unsafe;
				bool is_no_return;
				std::optional<uint32_t> call_conv; // pir::CallingConvention
			};
			[[nodiscard]] auto analyze_func_type_attrs(
				const AST::FuncType& func_type, evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Expected<FuncTypeAttrs, Result>;



			struct FuncParamAttrs{
				bool is_must_label;
			};
			[[nodiscard]] auto analyze_func_param_attrs(
				const AST::FuncDef::Param& param, evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Result<FuncParamAttrs>;



			struct InterfaceAttrs{
				bool is_private;
				bool is_non_polymorphic;
			};
			[[nodiscard]] auto analyze_interface_attrs(
				const AST::InterfaceDef& interface_def,
				evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Expected<InterfaceAttrs, Result>;



			struct SwitchAttrs{
				bool is_no_jump;
				bool is_partial;
			};
			[[nodiscard]] auto analyze_switch_attrs(
				const AST::AttributeBlock& attribute_block,
				evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Result<SwitchAttrs>;


			struct WhenSwitchAttrs{
				bool is_no_jump;
				bool is_partial;
			};
			[[nodiscard]] auto analyze_when_switch_attrs(
				const AST::AttributeBlock& attribute_block,
				evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Result<WhenSwitchAttrs>;



			struct AsmAttrs{
				bool is_side_effect;
				bool is_align_stack;
				evo::SmallVector<std::string_view> clobbers;
			};
			[[nodiscard]] auto analyze_asm_attrs(
				const AST::AttributeBlock& attribute_block,
				evo::ArrayProxy<Instruction::AttributeParams> attribute_params_info
			) -> evo::Result<AsmAttrs>;


			///////////////////////////////////
			// propogate finished

			auto propagate_finished_impl(
				evo::SmallVector<SymbolProc::ID>& waited_on_by_list,
				evo::SmallVector<SymbolProc::ID, 256>& symbol_procs_to_put_in_work_queue
			) -> void;

			auto propagate_finished_decl() -> void;
			auto propagate_finished_def() -> void;
			auto propagate_finished_decl_def() -> void;
			auto propagate_finished_pir_decl() -> void;
			auto propagate_finished_pir_def() -> void;

			auto put_propogated_symbol_procs_into_work_queue(evo::ArrayProxy<SymbolProc::ID> symbol_procs) -> void;




			///////////////////////////////////
			// exec value gets / returns

			auto get_type(SymbolProc::TypeID symbol_proc_type_id) -> TypeInfo::VoidableID;
			auto return_type(SymbolProc::TypeID symbol_proc_type_id, TypeInfo::VoidableID&& id) -> void;

			auto get_term_info(SymbolProc::TermInfoID symbol_proc_term_info_id) -> TermInfo&;
			auto return_term_info(SymbolProc::TermInfoID symbol_proc_term_info_id, auto&&... args) -> void;

			auto get_struct_instantiation(SymbolProc::StructInstantiationID instantiation_id)
				-> const SymbolProc::StructInstantiationInfo&;
			auto return_struct_instantiation(
				SymbolProc::StructInstantiationID instantiation_id,
				const BaseType::StructTemplate::Instantiation& instantiation,
				bool requires_pub
			) -> void;
			auto return_struct_instantiation(
				SymbolProc::StructInstantiationID instantiation_id,
				const BaseType::AliasTemplate::Instantiation& instantiation,
				bool requires_pub
			) -> void;
			auto return_struct_instantiation(
				SymbolProc::StructInstantiationID instantiation_id, BaseType::StructTemplateDeducer::ID deducer_id
			) -> void;
			auto return_struct_instantiation(
				SymbolProc::StructInstantiationID instantiation_id, BaseType::AliasTemplateDeducer::ID deducer_id
			) -> void;



			///////////////////////////////////
			// error handling / diagnostics

			struct TypeCheckInfo{
				bool ok;
				bool requires_implicit_conversion; // value is undefined if .ok == false

				evo::SmallVector<DeducerMatchOutput::DeducedTerm> deduced_terms;
				std::optional<Result> special_result; // only set if should be checked
				                                      // set by interface match or comptime implicit conversion

				struct InitAssignFunc{ sema::Func::ID func_id; };
				struct AssignFunc{ sema::Func::ID func_id; };
				using NonAutoImplicitConversionTarget = evo::Variant<std::monostate, InitAssignFunc, AssignFunc>;
				NonAutoImplicitConversionTarget non_auto_implicit_conversion_target;

				#if defined(PCIT_CONFIG_DEBUG)
					~TypeCheckInfo(){
						evo::debugAssert(
							this->special_result.has_value() == false,
							"If a special result from interface match has value, it should be checked and cleared"
						);
						evo::debugAssert(
							this->non_auto_implicit_conversion_target.is<std::monostate>(),
							"If a non auto implicit conversion target has value, handle_non_auto_implicit_conversion()"
						);
					}
				#endif

				public:
					[[nodiscard]] static auto fail() -> TypeCheckInfo {
						return TypeCheckInfo(false, false, {}, std::nullopt, std::monostate());
					}
					[[nodiscard]] static auto fail(Result result) -> TypeCheckInfo {
						return TypeCheckInfo(false, false, {}, result, std::monostate());
					}

					[[nodiscard]] static auto success(bool requires_implicit_conversion) -> TypeCheckInfo {
						return TypeCheckInfo(true, requires_implicit_conversion, {}, std::nullopt, std::monostate());
					}
					[[nodiscard]] static auto success(
						bool requires_implicit_conversion,
						evo::SmallVector<DeducerMatchOutput::DeducedTerm>&& deduced_terms
					) -> TypeCheckInfo {
						return TypeCheckInfo(
							true, requires_implicit_conversion, std::move(deduced_terms), std::nullopt, std::monostate()
						);
					}
					[[nodiscard]] static auto success(InitAssignFunc init_func) -> TypeCheckInfo {
						return TypeCheckInfo(true, true, {}, std::nullopt, init_func);
					}
					[[nodiscard]] static auto success(AssignFunc assign_func) -> TypeCheckInfo {
						return TypeCheckInfo(true, true, {}, std::nullopt, assign_func);
					}


					auto extractSpecialResult() -> Result {
						const Result output = *this->special_result;
						this->special_result.reset();
						return output;
					}

					auto extractSpecialResultForReturning() -> Result {
						if(this->special_result.has_value()){
							const Result output = *this->special_result;
							this->special_result.reset();
							return output;
						}else{
							return Result::ERROR;
						}
					}


				private:
					TypeCheckInfo(
						bool _ok,
						bool _requires_implicit_conversion,
						evo::SmallVector<DeducerMatchOutput::DeducedTerm>&& _deduced_terms,
						std::optional<Result> _special_result,
						evo::Variant<std::monostate, InitAssignFunc, AssignFunc> _non_auto_implicit_conversion_target
					) : ok(_ok),
						requires_implicit_conversion(_requires_implicit_conversion),
						deduced_terms(std::move(_deduced_terms)),
						special_result(_special_result),
						non_auto_implicit_conversion_target(_non_auto_implicit_conversion_target)
					{}
			};


			auto type_qualifiers_check(
				evo::ArrayProxy<TypeInfo::Qualifier> expected_qualifiers,
				evo::ArrayProxy<TypeInfo::Qualifier> got_qualifiers
			) -> evo::Result<bool>; // bool is if is implicit conversion to optional


			template<bool MAY_DO_IMPLICIT_CONVERSION, bool MAY_EMIT_ERROR, bool IS_COMPTIME>
			[[nodiscard]] auto type_check(
				TypeInfo::ID expected_type_id,
				TermInfo& got_expr,
				std::string_view expected_type_location_name,
				Diagnostic::Location location,
				bool is_initialization = true,
				std::optional<unsigned> multi_type_index = std::nullopt
			) -> TypeCheckInfo;


			template<bool MAY_DO_IMPLICIT_CONVERSION, bool MAY_EMIT_ERROR, bool IS_COMPTIME>
			[[nodiscard]] auto type_check_from_struct(
				const TypeInfo& got_type,
				TypeInfo::ID decayed_expected_type_id,
				// from actual call
				TypeInfo::ID expected_type_id,
				TermInfo& got_expr,
				std::string_view expected_type_location_name,
				Diagnostic::Location location,
				bool is_initialization,
				std::optional<unsigned> multi_type_index
			) -> std::optional<TypeCheckInfo>;


			template<bool MAY_DO_IMPLICIT_CONVERSION, bool MAY_EMIT_ERROR, bool IS_COMPTIME>
			[[nodiscard]] auto type_check_to_struct(
				const TypeInfo& expected_type,
				TypeInfo::ID decayed_got_type_id,
				// from actual call
				TypeInfo::ID expected_type_id,
				TermInfo& got_expr,
				std::string_view expected_type_location_name,
				Diagnostic::Location location,
				bool is_initialization,
				std::optional<unsigned> multi_type_index
			) -> TypeCheckInfo;


			template<bool MAY_DO_IMPLICIT_CONVERSION, bool MAY_EMIT_ERROR, bool IS_COMPTIME>
			[[nodiscard]] auto type_check_to_function(
				const TypeInfo& expected_type,
				const TypeInfo& got_type,
				// from actual call
				TypeInfo::ID expected_type_id,
				TermInfo& got_expr,
				std::string_view expected_type_location_name,
				Diagnostic::Location location,
				std::optional<unsigned> multi_type_index
			) -> TypeCheckInfo;


			template<bool MAY_DO_IMPLICIT_CONVERSION, bool MAY_EMIT_ERROR, bool IS_COMPTIME>
			[[nodiscard]] auto type_check_array_to_array_ref(
				const TypeInfo& expected_type,
				const TypeInfo& got_type,
				// from actual call
				TypeInfo::ID expected_type_id,
				TermInfo& got_expr,
				std::string_view expected_type_location_name,
				Diagnostic::Location location,
				std::optional<unsigned> multi_type_index
			) -> TypeCheckInfo;


			template<bool MAY_DO_IMPLICIT_CONVERSION, bool MAY_EMIT_ERROR, bool IS_COMPTIME>
			[[nodiscard]] auto type_check_to_poly_interface_ref(
				const TypeInfo& expected_type,
				const TypeInfo& got_type,
				TypeInfo::ID decayed_got_type_id,
				// from actual call
				TypeInfo::ID expected_type_id,
				TermInfo& got_expr,
				std::string_view expected_type_location_name,
				Diagnostic::Location location,
				std::optional<unsigned> multi_type_index
			) -> TypeCheckInfo;


			template<bool MAY_DO_IMPLICIT_CONVERSION, bool MAY_EMIT_ERROR, bool IS_COMPTIME>
			[[nodiscard]] auto type_check_to_interface_map(
				const TypeInfo& expected_type,
				TypeInfo::ID decayed_got_type_id,
				// from actual call
				TypeInfo::ID expected_type_id,
				TermInfo& got_expr,
				std::string_view expected_type_location_name,
				Diagnostic::Location location,
				std::optional<unsigned> multi_type_index
			) -> TypeCheckInfo;


			template<bool MAY_DO_IMPLICIT_CONVERSION, bool MAY_EMIT_ERROR, bool IS_COMPTIME>
			[[nodiscard]] auto type_check_to_interface_ptr_map(
				const TypeInfo& expected_type,
				// from actual call
				TypeInfo::ID expected_type_id,
				TermInfo& got_expr,
				std::string_view expected_type_location_name,
				Diagnostic::Location location,
				std::optional<unsigned> multi_type_index
			) -> TypeCheckInfo;



			[[nodiscard]] auto handle_non_auto_implicit_conversion(
				TypeCheckInfo::NonAutoImplicitConversionTarget& non_auto_implicit_conversion_target,
				const TermInfo& lhs,
				sema::Expr value,
				const AST::Infix& infix
			) -> Result;


			struct DeducerCountAndDepth{
				unsigned count;
				unsigned depth;

				[[nodiscard]] auto operator==(const DeducerCountAndDepth& rhs) const -> bool {
					return this->count == rhs.count && this->depth == rhs.depth;
				}

				[[nodiscard]] auto operator<(const DeducerCountAndDepth& rhs) const -> bool {
					if(this->count != rhs.count){ return this->count > rhs.count; } // `>` is correct
					return this->depth < rhs.depth;
				}
			};
			[[nodiscard]] static auto calc_deducer_count_and_depth(const Source& source, AST::Node node)
				-> DeducerCountAndDepth;


			auto error_type_mismatch(
				TypeInfo::ID expected_type_id,
				const TermInfo& got_expr,
				std::string_view expected_type_location_name,
				const auto& location,
				std::optional<unsigned> multi_type_index = std::nullopt
			) -> void;

			auto diagnostic_print_type_info(
				TypeInfo::VoidableID type_id,
				evo::SmallVector<Diagnostic::Info>& infos,
				std::string_view message
			) const -> void;

			auto diagnostic_print_type_info(
				TypeInfo::ID type_id,
				evo::SmallVector<Diagnostic::Info>& infos,
				std::string_view message
			) const -> void;

			auto diagnostic_print_type_info(
				const TermInfo& term_info,
				std::optional<unsigned> multi_type_index,
				evo::SmallVector<Diagnostic::Info>& infos,
				std::string_view message
			) const -> void;


			auto diagnostic_print_type_info_impl(
				TypeInfo::ID type_id,
				evo::SmallVector<Diagnostic::Info>& infos,
				std::string_view message
			) const -> void;



			enum class SpecialMemberFailKind{
				COPY,
				MOVE,
			};

			template<SpecialMemberFailKind MEMBER>
			auto diagnostic_print_special_member_fail(
				TypeInfo::ID type_id, evo::SmallVector<Diagnostic::Info>& infos
			) -> void;



			[[nodiscard]] auto make_qualifiers_read_only_if_needed(std::span<TypeInfo::Qualifier> qualifiers) -> void;


			[[nodiscard]] auto check_term_isnt_type(const TermInfo& term_info, const auto& location) -> evo::Result<>;


			[[nodiscard]] auto add_ident_to_scope(
				std::string_view ident_str, const auto& ast_node, bool include_shadow_checks, auto&&... ident_id_info
			) -> evo::Result<> {
				return this->add_ident_to_scope(
					this->scope,
					ident_str,
					ast_node,
					include_shadow_checks,
					std::forward<decltype(ident_id_info)>(ident_id_info)...
				);
			}

			[[nodiscard]] auto add_ident_to_scope(
				sema::ScopeManager::Scope& target_scope,
				std::string_view ident_str,
				const auto& ast_node,
				bool include_shadow_checks,
				auto&&... ident_id_info
			) -> evo::Result<>;


			template<bool IS_SHADOWING>
			auto error_already_defined(
				const auto& redef_id,
				std::string_view ident_str,
				const sema::ScopeLevel::IdentID& first_defined_id,
				sema::Func::ID attempted_decl_func_id
			) -> void {
				this->error_already_defined_impl<IS_SHADOWING>(
					redef_id, ident_str, first_defined_id, attempted_decl_func_id
				);
			}

			template<bool IS_SHADOWING>
			auto error_already_defined(
				const auto& redef_id,
				std::string_view ident_str,
				const sema::ScopeLevel::IdentID& first_defined_id
			) -> void {
				this->error_already_defined_impl<IS_SHADOWING>(redef_id, ident_str, first_defined_id, std::nullopt);
			}

			template<bool IS_SHADOWING>
			auto error_already_defined_impl(
				const auto& redef_id,
				std::string_view ident_str,
				const sema::ScopeLevel::IdentID& first_defined_id,
				std::optional<sema::Func::ID> attempted_decl_func_id
			) -> void;


			[[nodiscard]] auto print_term_type(
				const TermInfo& term_info, std::optional<unsigned> multi_type_index = std::nullopt
			) const -> std::string;


			[[nodiscard]] auto check_scope_isnt_terminated(const auto& location) -> evo::Result<>;


			auto add_instantiation_locations_to_infos(evo::SmallVector<Diagnostic::Info>& infos) -> void {
				if(this->symbol_proc.instantiation_locations.empty() == false){
					auto sub_infos = evo::SmallVector<Diagnostic::Info>();
					sub_infos.reserve(this->symbol_proc.instantiation_locations.size());

					for(
						size_t i = this->symbol_proc.instantiation_locations.size() - 1;
						const Diagnostic::Location& instantiation_location
						: this->symbol_proc.instantiation_locations | std::views::reverse
					){
						sub_infos.emplace_back(std::format("Instantiation depth {}:", i), instantiation_location);
						i -= 1;
					}

					infos.emplace_back(
						"Template instantiation context:", Diagnostic::Location::NONE, std::move(sub_infos)
					);
				}
			}


			auto emit_fatal(std::string&& string, const auto& node, evo::SmallVector<Diagnostic::Info>&& infos)
			-> void {
				this->add_instantiation_locations_to_infos(infos);
				this->context.emitFatal(std::move(string), this->get_location(node), std::move(infos));
			}
			auto emit_fatal(std::string&& string, const auto& node, Diagnostic::Info info) -> void {
				this->emit_fatal(std::move(string), node, evo::SmallVector<Diagnostic::Info>{info});
			}
			auto emit_fatal(std::string&& string, const auto& node) -> void {
				this->emit_fatal(std::move(string), node, evo::SmallVector<Diagnostic::Info>{});
			}


			auto emit_error(std::string&& string, const auto& node, evo::SmallVector<Diagnostic::Info>&& infos)
			-> void {
				this->add_instantiation_locations_to_infos(infos);
				this->context.emitError(std::move(string), this->get_location(node), std::move(infos));
			}
			auto emit_error(std::string&& string, const auto& node, Diagnostic::Info info) -> void {
				this->emit_error(std::move(string), node, evo::SmallVector<Diagnostic::Info>{info});
			}
			auto emit_error(std::string&& string, const auto& node) -> void {
				this->emit_error(std::move(string), node, evo::SmallVector<Diagnostic::Info>{});
			}


			auto emit_warning(std::string&& string, const auto& node, evo::SmallVector<Diagnostic::Info>&& infos)
			-> void {
				this->add_instantiation_locations_to_infos(infos);
				this->context.emitWarning(std::move(string), this->get_location(node), std::move(infos));
			}
			auto emit_warning(std::string&& string, const auto& node, Diagnostic::Info info) -> void {
				this->emit_warning(std::move(string), node, evo::SmallVector<Diagnostic::Info>{info});
			}
			auto emit_warning(std::string&& string, const auto& node) -> void {
				this->emit_warning(std::move(string), node, evo::SmallVector<Diagnostic::Info>{});
			}



			///////////////////////////////////
			// get location

			[[nodiscard]] auto get_sema_location(const auto& location) -> sema::Location {
				return this->get_sema_location(this->get_location(location));
			}

			[[nodiscard]] auto get_sema_location(const Diagnostic::Location& location) -> sema::Location;


			[[nodiscard]] auto get_location(Diagnostic::Location::None) const -> Diagnostic::Location {
				return Diagnostic::Location::NONE;
			}

			[[nodiscard]] auto get_location(const Diagnostic::Location& location) const -> Diagnostic::Location {
				return location;
			}

			[[nodiscard]] auto get_location(const sema::ScopeLevel::ModuleInfo& module_info) const
			-> Diagnostic::Location {
				return this->get_location(module_info.tokenID);
			}

			[[nodiscard]] auto get_location(const sema::ScopeLevel::CFamilyModuleInfo& module_info) const
			-> Diagnostic::Location {
				return this->get_location(module_info.tokenID);
			}

			[[nodiscard]] auto get_location(const sema::ScopeLevel::TemplateTypeParam& template_type_param) const
			-> Diagnostic::Location {
				return this->get_location(template_type_param.location);
			}

			[[nodiscard]] auto get_location(const sema::ScopeLevel::TemplateExprParam& template_expr_param) const
			-> Diagnostic::Location {
				return this->get_location(template_expr_param.location);
			}

			[[nodiscard]] auto get_location(const sema::ScopeLevel::DeducedType& deduced_type) const
			-> Diagnostic::Location {
				return this->get_location(deduced_type.location);
			}

			[[nodiscard]] auto get_location(const sema::ScopeLevel::DeducedExpr& deduced_expr) const
			-> Diagnostic::Location {
				return this->get_location(deduced_expr.location);
			}

			[[nodiscard]] auto get_location(const sema::ScopeLevel::MemberVar& member_var) const
			-> Diagnostic::Location {
				return this->get_location(member_var.location);
			}

			[[nodiscard]] auto get_location(const sema::ScopeLevel::UnionField& union_field) const
			-> Diagnostic::Location {
				return this->get_location(union_field.location);
			}

			[[nodiscard]] auto get_location(const sema::ScopeLevel::ForUnrollIndex& for_unroll_index) const
			-> Diagnostic::Location {
				return this->get_location(for_unroll_index.location);
			}

			[[nodiscard]] auto get_location(sema::Func::ID func_id) const -> Diagnostic::Location {
				return Diagnostic::Location::get(func_id, this->context);
			}

			[[nodiscard]] auto get_location(const sema::Func& func) const -> Diagnostic::Location {
				return Diagnostic::Location::get(func, this->context);
			}

			[[nodiscard]] auto get_location(sema::FuncAlias::ID func_alias_id) const -> Diagnostic::Location {
				return Diagnostic::Location::get(func_alias_id, this->context);
			}

			[[nodiscard]] auto get_location(const sema::FuncAlias& func_alias) const -> Diagnostic::Location {
				return Diagnostic::Location::get(func_alias, this->context);
			}

			[[nodiscard]] auto get_location(const sema::TemplatedFuncID& templated_func) const -> Diagnostic::Location {
				return Diagnostic::Location::get(templated_func, this->context);
			}

			[[nodiscard]] auto get_location(const sema::GlobalVarID& var) const -> Diagnostic::Location {
				return Diagnostic::Location::get(var, this->context);
			}

			[[nodiscard]] auto get_location(const sema::VarID& var) const -> Diagnostic::Location {
				return Diagnostic::Location::get(var, this->source, this->context);
			}

			[[nodiscard]] auto get_location(sema::ParamID param_id) const -> Diagnostic::Location {
				const sema::Param& param = this->context.getSemaBuffer().getParam(param_id);

				const AST::FuncDef& current_ast_func =
					this->source.getASTBuffer().getFuncDef(this->symbol_proc.ast_node);

				return this->get_location(current_ast_func.params[param.index].name);
			}

			[[nodiscard]] auto get_location(sema::VariadicParamID param_id) const -> Diagnostic::Location {
				const sema::VariadicParam& param = this->context.getSemaBuffer().getVariadicParam(param_id);

				const AST::FuncDef& current_ast_func =
					this->source.getASTBuffer().getFuncDef(this->symbol_proc.ast_node);

				return this->get_location(current_ast_func.params[param.startIndex].name);
			}

			[[nodiscard]] auto get_location(sema::ScopeLevel::ExtractedVariadicParam extracted_variadic_param) const
			-> Diagnostic::Location {
				return this->get_location(extracted_variadic_param.param_id);
			}

			[[nodiscard]] auto get_location(sema::ReturnParam::ID return_param_id) const -> Diagnostic::Location {
				const sema::ReturnParam& return_param = this->context.getSemaBuffer().getReturnParam(return_param_id);

				return this->get_location(this->get_current_func().returnParamIdents[return_param.index]);
			}

			[[nodiscard]] auto get_location(sema::ErrorReturnParam::ID error_param_id) const -> Diagnostic::Location {
				const sema::ErrorReturnParam& error_param =
					this->context.getSemaBuffer().getErrorReturnParam(error_param_id);

				return this->get_location(this->get_current_func().errorParamIdents[error_param.index]);
			}

			[[nodiscard]] auto get_location(sema::BlockExprOutput::ID block_expr_output_id) const
			-> Diagnostic::Location {
				const sema::BlockExprOutput& block_expr_output =
					this->context.getSemaBuffer().getBlockExprOutput(block_expr_output_id);
				return this->get_location(block_expr_output.ident);
			}

			[[nodiscard]] auto get_location(sema::ExceptParamID except_param_id) const -> Diagnostic::Location {
				const sema::ExceptParam& except_param = this->context.getSemaBuffer().getExceptParam(except_param_id);
				return this->get_location(except_param.ident);
			}

			[[nodiscard]] auto get_location(sema::ForParamID for_param_id) const -> Diagnostic::Location {
				const sema::ForParam& for_param = this->context.getSemaBuffer().getForParam(for_param_id);
				return this->get_location(for_param.ident);
			}

			[[nodiscard]] auto get_location(sema::OptCondUnwrapID opt_cond_unwrap_id) const -> Diagnostic::Location {
				const sema::OptCondUnwrap& opt_cond_unwrap =
					this->context.getSemaBuffer().getOptCondUnwrap(opt_cond_unwrap_id);
				return this->get_location(opt_cond_unwrap.ident);
			}


			[[nodiscard]] auto get_location(BaseType::Alias::ID alias_id) const -> Diagnostic::Location {
				return Diagnostic::Location::get(alias_id, this->context);
			}
			[[nodiscard]] auto get_location(const BaseType::Alias& alias_type) const -> Diagnostic::Location {
				return Diagnostic::Location::get(alias_type, this->context);
			}

			[[nodiscard]] auto get_location(BaseType::DistinctAlias::ID distinct_alias_id) const
			-> Diagnostic::Location {
				return Diagnostic::Location::get(distinct_alias_id, this->context);
			}
			[[nodiscard]] auto get_location(const BaseType::DistinctAlias& distinct_alias_type) const
			-> Diagnostic::Location {
				return Diagnostic::Location::get(distinct_alias_type, this->context);
			}

			[[nodiscard]] auto get_location(BaseType::AliasTemplate::ID alias_template_id) const
			-> Diagnostic::Location {
				return Diagnostic::Location::get(alias_template_id, this->context);
			}
			[[nodiscard]] auto get_location(const BaseType::AliasTemplate& alias_template_type) const
			-> Diagnostic::Location {
				return Diagnostic::Location::get(alias_template_type, this->context);
			}

			[[nodiscard]] auto get_location(BaseType::Struct::ID struct_id) const -> Diagnostic::Location {
				return Diagnostic::Location::get(struct_id, this->context);
			}
			[[nodiscard]] auto get_location(const BaseType::Struct& struct_type) const -> Diagnostic::Location {
				return Diagnostic::Location::get(struct_type, this->context);
			}

			[[nodiscard]] auto get_location(BaseType::Union::ID union_id) const -> Diagnostic::Location {
				return Diagnostic::Location::get(union_id, this->context);
			}
			[[nodiscard]] auto get_location(const BaseType::Union& union_type) const -> Diagnostic::Location {
				return Diagnostic::Location::get(union_type, this->context);
			}

			[[nodiscard]] auto get_location(BaseType::Enum::ID enum_id) const -> Diagnostic::Location {
				return Diagnostic::Location::get(enum_id, this->context);
			}
			[[nodiscard]] auto get_location(const BaseType::Enum& enum_type) const -> Diagnostic::Location {
				return Diagnostic::Location::get(enum_type, this->context);
			}

			[[nodiscard]] auto get_location(BaseType::Interface::ID interface_id) const -> Diagnostic::Location {
				return Diagnostic::Location::get(interface_id, this->context);
			}

			[[nodiscard]] auto get_location(const BaseType::Interface& interface_type) const -> Diagnostic::Location {
				return Diagnostic::Location::get(interface_type, this->context);
			}

			[[nodiscard]] auto get_location(sema::TemplatedStruct::ID templated_struct_id) const
			-> Diagnostic::Location {
				const sema::TemplatedStruct& templated_struct =
					this->context.sema_buffer.getTemplatedStruct(templated_struct_id);

				return Diagnostic::Location::get(
					templated_struct.symbolProc.ast_node,
					this->context.getSourceManager()[templated_struct.symbolProc.source_id]
				);
			}

			[[nodiscard]] auto get_location(sema::AliasOfTemplate::ID alias_of_template_id) const
			-> Diagnostic::Location {
				const sema::AliasOfTemplate& alias_of_template =
					this->context.sema_buffer.getAliasOfTemplate(alias_of_template_id);

				return Diagnostic::Location::get(
					alias_of_template.ident,
					this->context.getSourceManager()[alias_of_template.sourceID]
				);
			}

			[[nodiscard]] auto get_location(sema::DeletedType::ID deleted_type_id) const
			-> Diagnostic::Location {
				const sema::DeletedType& deleted_type = this->context.sema_buffer.getDeletedType(deleted_type_id);

				return Diagnostic::Location::get(
					deleted_type.ident, this->context.getSourceManager()[deleted_type.sourceID]
				);
			}




			[[nodiscard]] auto get_location(sema::ScopeLevel::LifetimeStateID lifetime_state_id) const
			-> Diagnostic::Location {
				return lifetime_state_id.visit([&](const auto& id) -> Diagnostic::Location {
					using IDType = std::decay_t<decltype(id)>;

					if constexpr(std::is_same<IDType, sema::Var::ID>()){
						return this->get_location(id);

					}else if constexpr(std::is_same<IDType, sema::Param::ID>()){
						return this->get_location(id);

					}else if constexpr(std::is_same<IDType, sema::ReturnParam::ID>()){
						return this->get_location(id);

					}else if constexpr(std::is_same<IDType, sema::ErrorReturnParam::ID>()){
						return this->get_location(id);

					}else if constexpr(std::is_same<IDType, sema::BlockExprOutput::ID>()){
						return this->get_location(id);

					}else if constexpr(std::is_same<IDType, sema::ExceptParam::ID>()){
						return this->get_location(id);

					}else if constexpr(std::is_same<IDType, sema::ForParam::ID>()){
						return this->get_location(id);

					}else if constexpr(std::is_same<IDType, sema::OptCondUnwrap::ID>()){
						return this->get_location(id);

					}else if constexpr(std::is_same<IDType, sema::ReturnParamAccessorLifetimeStateID>()){
						return this->get_location(id.id);

					}else if constexpr(std::is_same<IDType, sema::SpecialMemberThisAccessorLifetimeStateID>()){
						return this->get_location(this->get_current_func().params[0].ident.as<Token::ID>());

					}else if constexpr(std::is_same<IDType, sema::UninitPtrLocalVar>()){
						return this->get_location(id.varID);

					}else{
						static_assert(false, "Unknown value state ID");
					}
				});
			}


			[[nodiscard]] auto get_location(const auto& node) const -> Diagnostic::Location {
				return Diagnostic::Location::get(node, this->source);
			}


			///////////////////////////////////
			// constructor

			SemanticAnalyzer(
				Context& _context,
				Source& _source,
				SymbolProc& _symbol_proc,
				sema::ScopeManager::Scope& _scope
			) : context(_context),
				source(_source),
				symbol_proc(_symbol_proc),
				scope(_scope)
			{}

		private:
			Context& context;
			Source& source;
			SymbolProc& symbol_proc;
			sema::ScopeManager::Scope& scope;

			std::optional<core::TimerNS::Runner> timer{std::nullopt};


			struct PIRTimer{
				PIRTimer(
					core::TimerNS& _sema_timer,
					core::TimerNS::Runner& _sema_runner,
					core::TimerNS::Runner&& _pir_runner
				) : sema_timer(_sema_timer), sema_runner(_sema_runner), pir_runner(std::move(_pir_runner)) {}

				~PIRTimer(){
					this->pir_runner.stop();
					this->sema_runner = this->sema_timer.start();
				}

				core::TimerNS& sema_timer;
				core::TimerNS::Runner& sema_runner;
				core::TimerNS::Runner pir_runner;
			};

			[[nodiscard]] auto set_scope_pir_timer() -> PIRTimer {
				this->timer->stop();
				return PIRTimer(
					this->context.getTimers().semantic_analysis,
					*this->timer,
					this->context.getTimers().lower_to_pir_comptime.start()
				);
			}


			friend class Attribute;
			friend class ConditionalAttribute;
	};



	inline auto analyze_semantics(Context& context, SymbolProc::ID symbol_proc_id) -> void {
		return SemanticAnalyzer::create(context, symbol_proc_id).analyze();
	}


}
