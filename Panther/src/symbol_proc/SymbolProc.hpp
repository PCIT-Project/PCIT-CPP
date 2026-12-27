////////////////////////////////////////////////////////////////////////////////////
//                                                                                //
// Part of PCIT-CPP, under the Apache License v2.0 with LLVM and PCIT exceptions. //
// You may not use this file except in compliance with the License.               //
// See `https://github.com/PCIT-Project/PCIT-CPP/blob/main/LICENSE`for info.      //
//                                                                                //
////////////////////////////////////////////////////////////////////////////////////


#pragma once

#include <unordered_set>

#include <Evo.hpp>
#include <PCIT_core.hpp>

#include "../../include/source/source_data.hpp"
#include "../../include/AST/AST.hpp"
#include "../sema/TermInfo.hpp"
#include "./symbol_proc_ids.hpp"
#include "../../include/TypeManager.hpp"
#include "../sema/ScopeManager.hpp"
#include "../../include/Diagnostic.hpp"


namespace pcit::panther{

	struct SymbolProcTermInfoID : public core::UniqueID<uint32_t, struct SymbolProcTermInfoID> { 
		using core::UniqueID<uint32_t, SymbolProcTermInfoID>::UniqueID;
	};


	struct SymbolProcTypeID : public core::UniqueID<uint32_t, struct SymbolProcTypeID> { 
		using core::UniqueID<uint32_t, SymbolProcTypeID>::UniqueID;
	};


	struct SymbolProcStructInstantiationID : public core::UniqueID<uint32_t, struct SymbolProcStructInstantiationID> { 
		using core::UniqueID<uint32_t, SymbolProcStructInstantiationID>::UniqueID;
	};



	struct SymbolProcInstructionIndex : public core::UniqueID<uint32_t, struct SymbolProcInstructionIndex> { 
		using core::UniqueID<uint32_t, SymbolProcInstructionIndex>::UniqueID;
	};
}




namespace pcit::core{

	template<>
	struct OptionalInterface<panther::SymbolProcTermInfoID>{
		static constexpr auto init(panther::SymbolProcTermInfoID* id) -> void {
			std::construct_at(id, std::numeric_limits<uint32_t>::max());
		}

		static constexpr auto has_value(const panther::SymbolProcTermInfoID& id) -> bool {
			return id.get() != std::numeric_limits<uint32_t>::max();
		}
	};


	template<>
	struct OptionalInterface<panther::SymbolProcTypeID>{
		static constexpr auto init(panther::SymbolProcTypeID* id) -> void {
			std::construct_at(id, std::numeric_limits<uint32_t>::max());
		}

		static constexpr auto has_value(const panther::SymbolProcTypeID& id) -> bool {
			return id.get() != std::numeric_limits<uint32_t>::max();
		}
	};


	template<>
	struct OptionalInterface<panther::SymbolProcStructInstantiationID>{
		static constexpr auto init(panther::SymbolProcStructInstantiationID* id) -> void {
			std::construct_at(id, std::numeric_limits<uint32_t>::max());
		}

		static constexpr auto has_value(const panther::SymbolProcStructInstantiationID& id) -> bool {
			return id.get() != std::numeric_limits<uint32_t>::max();
		}
	};



	template<>
	struct OptionalInterface<panther::SymbolProcInstructionIndex>{
		static constexpr auto init(panther::SymbolProcInstructionIndex* id) -> void {
			std::construct_at(id, std::numeric_limits<uint32_t>::max());
		}

		static constexpr auto has_value(const panther::SymbolProcInstructionIndex& id) -> bool {
			return id.get() != std::numeric_limits<uint32_t>::max();
		}
	};

}





namespace std{

	template<>
	class optional<pcit::panther::SymbolProcTermInfoID> 
		: public pcit::core::Optional<pcit::panther::SymbolProcTermInfoID>{
		public:
			using pcit::core::Optional<pcit::panther::SymbolProcTermInfoID>::Optional;
			using pcit::core::Optional<pcit::panther::SymbolProcTermInfoID>::operator=;
	};


	template<>
	class optional<pcit::panther::SymbolProcTypeID> 
		: public pcit::core::Optional<pcit::panther::SymbolProcTypeID>{
		public:
			using pcit::core::Optional<pcit::panther::SymbolProcTypeID>::Optional;
			using pcit::core::Optional<pcit::panther::SymbolProcTypeID>::operator=;
	};


	template<>
	class optional<pcit::panther::SymbolProcStructInstantiationID> 
		: public pcit::core::Optional<pcit::panther::SymbolProcStructInstantiationID>{
		public:
			using pcit::core::Optional<pcit::panther::SymbolProcStructInstantiationID>::Optional;
			using pcit::core::Optional<pcit::panther::SymbolProcStructInstantiationID>::operator=;
	};


	template<>
	class optional<pcit::panther::SymbolProcInstructionIndex> 
		: public pcit::core::Optional<pcit::panther::SymbolProcInstructionIndex>{
		public:
			using pcit::core::Optional<pcit::panther::SymbolProcInstructionIndex>::Optional;
			using pcit::core::Optional<pcit::panther::SymbolProcInstructionIndex>::operator=;
	};

}


namespace pcit::panther{


	struct SymbolProcInstruction{
		using AttributeParams = evo::StaticVector<SymbolProcTermInfoID, 2>;

		struct TemplateParamInfo{
			const AST::TemplatePack::Param& param;
			std::optional<SymbolProcTypeID> type_id; // nullopt if is `Type`
			std::optional<SymbolProcTermInfoID> default_value;

			auto operator=(const TemplateParamInfo& rhs) -> TemplateParamInfo& {
				std::destroy_at(this); // just in case destruction becomes non-trivial
				std::construct_at(this, rhs);
				return *this;
			}
		};



		//////////////////
		// stmts valid in global scope

		struct NonLocalVarDecl{
			const AST::VarDef& var_def;
			evo::SmallVector<AttributeParams> attribute_params_info;
			SymbolProcTypeID type_id;
		};

		struct NonLocalVarDef{
			const AST::VarDef& var_def;
			std::optional<SymbolProcTermInfoID> value_id;
		};

		struct NonLocalVarDeclDef{
			const AST::VarDef& var_def;
			evo::SmallVector<AttributeParams> attribute_params_info;
			std::optional<SymbolProcTypeID> type_id;
			SymbolProcTermInfoID value_id;
		};

		struct NonLocalVarDelete{
			const AST::VarDef& var_def;
			evo::SmallVector<AttributeParams> attribute_params_info;
			std::optional<SymbolProcTermInfoID> value_id;
		};


		struct WhenCond{
			const AST::WhenConditional& when_cond;
			SymbolProcTermInfoID cond;
		};


		struct Alias{
			const AST::AliasDef& alias_def;
			evo::SmallVector<AttributeParams> attribute_params_info;
			SymbolProcTermInfoID aliased_type;
			BaseType::AliasTemplate::Instantiation* instantiation;
			std::optional<BaseType::AliasTemplate::ID> alias_template_id;
			std::optional<uint32_t> instantiation_id;

			[[nodiscard]] auto isInstantiation() const -> bool { return this->instantiation != nullptr; }
		};

		struct AliasTemplate{
			const AST::AliasDef& alias_def;
			evo::SmallVector<TemplateParamInfo> template_param_infos;
		};


		template<bool IS_INSTANTIATION>
		struct StructDecl{
			const AST::StructDef& struct_def;
			evo::SmallVector<AttributeParams> attribute_params_info;
			std::optional<BaseType::StructTemplate::ID> struct_template_id{};
			uint32_t instantiation_id = std::numeric_limits<uint32_t>::max();

			StructDecl(
				const AST::StructDef& _struct_def, evo::SmallVector<AttributeParams>&& _attribute_params_info
			) requires(!IS_INSTANTIATION) : struct_def(_struct_def), attribute_params_info(_attribute_params_info) {}

			StructDecl(
				const AST::StructDef& _struct_def,
				evo::SmallVector<AttributeParams>&& _attribute_params_info,
				BaseType::StructTemplate::ID _struct_template_id,
				uint32_t _instantiation_id
			) requires(IS_INSTANTIATION) :
				struct_def(_struct_def),
				attribute_params_info(_attribute_params_info),
				struct_template_id(_struct_template_id),
				instantiation_id(_instantiation_id)
			{}
		};


		struct TemplateStructDecl{
			const AST::StructDef& struct_def;
			evo::SmallVector<TemplateParamInfo> template_param_infos;
		};


		struct UnionDecl{
			const AST::UnionDef& union_def;
			evo::SmallVector<AttributeParams> attribute_params_info;
		};

		struct UnionAddFields{
			const AST::UnionDef& union_def;
			evo::SmallVector<SymbolProcTypeID> field_types;
		};


		struct EnumDecl{
			const AST::EnumDef& enum_def;
			std::optional<SymbolProcTypeID> underlying_type;
			evo::SmallVector<AttributeParams> attribute_params_info;
		};

		struct EnumAddEnumerator{
			const AST::EnumDef& enum_def;
			std::optional<SymbolProcTermInfoID> enumerator_value;
			size_t index;
		};



		struct FuncDeclExtractDeducers{
			SymbolProcTypeID param_type;
			size_t param_index;
		};


		template<bool IS_INSTANTIATION>
		struct FuncDecl{
			const AST::FuncDef& func_def;
			evo::SmallVector<AttributeParams> attribute_params_info;
			evo::SmallVector<std::optional<SymbolProcTermInfoID>> default_param_values;
			evo::SmallVector<evo::SmallVector<AttributeParams>> param_attribute_params;
			std::optional<SymbolProcTermInfoID> special_decl_arg;
			std::optional<sema::TemplatedFunc::ID> templated_func_id = std::nullopt;
			uint32_t instantiation_id = std::numeric_limits<uint32_t>::max();
			size_t num_extra_variadics = 0;

			// param type is nullopt if the param is `this`
			[[nodiscard]] auto params() const -> evo::ArrayProxy<std::optional<SymbolProcTypeID>> {
				return evo::ArrayProxy<std::optional<SymbolProcTypeID>>(
					this->types.data(), this->func_def.params.size()
				);
			}

			[[nodiscard]] auto returns() const -> evo::ArrayProxy<SymbolProcTypeID> {
				if(this->func_def.returns.size() == 0){
					return evo::ArrayProxy<SymbolProcTypeID>();
				}

				return evo::ArrayProxy<SymbolProcTypeID>(
					(SymbolProcTypeID*)&this->types[this->func_def.params.size()],
					this->func_def.returns.size()
				);
			}

			[[nodiscard]] auto error_returns() const -> evo::ArrayProxy<SymbolProcTypeID> {
				if(this->func_def.errorReturns.empty()){
					return evo::ArrayProxy<SymbolProcTypeID>();
					
				}else{
					return evo::ArrayProxy<SymbolProcTypeID>(
						(SymbolProcTypeID*)&this->types[this->func_def.params.size() + this->func_def.returns.size()],
						this->func_def.errorReturns.size()
					);
				}
			}


			FuncDecl(
				const AST::FuncDef& _func_def,
				evo::SmallVector<AttributeParams>&& _attribute_params_info,
				evo::SmallVector<std::optional<SymbolProcTermInfoID>>&& _default_param_values,
				evo::SmallVector<evo::SmallVector<AttributeParams>>&& _param_attribute_params,
				evo::SmallVector<std::optional<SymbolProcTypeID>>&& _types,
				std::optional<SymbolProcTermInfoID> _special_decl_arg
			) requires(!IS_INSTANTIATION) : 
				func_def(_func_def),
				attribute_params_info(std::move(_attribute_params_info)),
				default_param_values(std::move(_default_param_values)),
				param_attribute_params(std::move(_param_attribute_params)),
				special_decl_arg(_special_decl_arg),
				types(std::move(_types))
			{
				#if defined(PCIT_CONFIG_DEBUG)
					const size_t correct_num_types = this->func_def.params.size() 
						+ this->func_def.returns.size() 
						+ this->func_def.errorReturns.size();

					evo::debugAssert(this->types.size() == correct_num_types, "Recieved the incorrect number of types");
				#endif
			}


			FuncDecl(
				const AST::FuncDef& _func_def,
				evo::SmallVector<AttributeParams>&& _attribute_params_info,
				evo::SmallVector<std::optional<SymbolProcTermInfoID>>&& _default_param_values,
				evo::SmallVector<evo::SmallVector<AttributeParams>>&& _param_attribute_params,
				evo::SmallVector<std::optional<SymbolProcTypeID>>&& _types,
				std::optional<SymbolProcTermInfoID> _special_decl_arg,
				sema::TemplatedFunc::ID _templated_func_id,
				uint32_t _instantiation_id,
				size_t _num_extra_variadics
			) requires(IS_INSTANTIATION) : 
				func_def(_func_def),
				attribute_params_info(std::move(_attribute_params_info)),
				default_param_values(std::move(_default_param_values)),
				param_attribute_params(std::move(_param_attribute_params)),
				special_decl_arg(_special_decl_arg),
				types(std::move(_types)),
				templated_func_id(_templated_func_id),
				instantiation_id(_instantiation_id),
				num_extra_variadics(_num_extra_variadics)
			{
				#if defined(PCIT_CONFIG_DEBUG)
					const size_t correct_num_types = this->func_def.params.size() 
						+ this->func_def.returns.size() 
						+ this->func_def.errorReturns.size();

					evo::debugAssert(this->types.size() == correct_num_types, "Recieved the incorrect number of types");
				#endif
			}


			private:
				evo::SmallVector<std::optional<SymbolProcTypeID>> types;

				static_assert( // check that SymbolProcTypeID uses small std::optional optimization
					sizeof(SymbolProcTypeID) == sizeof(std::optional<SymbolProcTypeID>),
					"\"magically\" getting rid of the optional in `.returns()` and `.errorReturns()` is invalid"
				);
		};


		struct FuncExtern{
			const AST::FuncDef& func_def;
		};

		struct FuncPostDeclCheckingAndSetup{
			const AST::FuncDef& func_def;
		};

		struct FuncBodySetup{
			const AST::FuncDef& func_def;
		};

		struct FuncDef{
			const AST::FuncDef& func_def;
		};



		struct FuncPrepareComptimePIRIfNeeded{
			const AST::FuncDef& func_def;
		};

		struct FuncRTDiff{
			SymbolProcInstructionIndex start_index;
		};



		struct TemplateFuncBegin{
			const AST::FuncDef& func_def;
			evo::SmallVector<TemplateParamInfo> template_param_infos;
		};
		

		struct TemplateFuncSetParamIsDeducer{
			size_t param_index;
		};

		struct TemplateFuncEnd{
			const AST::FuncDef& func_def;
		};



		struct DeletedSpecialMethod{
			const AST::DeletedSpecialMethod& deleted_special_method;
			std::optional<SymbolProcTermInfoID> message;
		};

		struct FuncAliasDef{
			const AST::FuncAliasDef& func_alias_def;
			evo::SmallVector<AttributeParams> attribute_params_info;
			SymbolProcTermInfoID target;
		};



		struct InterfacePrepare{
			const AST::InterfaceDef& interface_def;
			evo::SmallVector<AttributeParams> attribute_params_info;
		};


		struct InterfaceFuncDef{
			const AST::FuncDef& func_def;
		};


		struct DeletedType{
			const AST::DeletedTypeDef& deleted_type_def;
			std::optional<SymbolProcTermInfoID> message;
		};




		struct InterfaceImplDecl{
			const AST::InterfaceImpl& interface_impl;
			SymbolProcTypeID target;
			evo::SmallVector<SymbolProcID> symbol_scope{};
		};

		struct InterfaceInDefImplDecl{
			const AST::InterfaceImpl& interface_impl;
			AST::Node interface_impl_node;
			SymbolProcTypeID target;
			evo::SmallVector<SymbolProcID> symbol_scope{};
		};

		struct InterfaceDeducerImplInstantiationDecl{
			const AST::InterfaceImpl& interface_impl;
			TypeInfo::ID instantiation_type_id;
			BaseType::Interface::Impl& created_impl;
		};

		struct InterfaceImplMethodLookup{
			Token::ID method_name;
		};

		struct InterfaceInDefImplMethod{
			SymbolProcID symbol_proc_id;
			bool isInterfaceImpl;
		};

		struct InterfaceImplDef{
			const AST::InterfaceImpl& interface_impl;
		};




		struct InterfaceMember{
			const AST::InterfaceMember& interface_member;
			SymbolProcTypeID interface_id;
		};




		//////////////////
		// stmt

		struct LocalVar{
			const AST::VarDef& var_def;
			evo::SmallVector<AttributeParams> attribute_params_info;
			std::optional<SymbolProcTypeID> type_id;
			SymbolProcTermInfoID value;
		};

		struct LocalFuncAlias{
			const AST::FuncAliasDef& func_alias_def;
			evo::SmallVector<AttributeParams> attribute_params_info;
			SymbolProcTermInfoID target;
		};

		struct LocalAlias{
			const AST::AliasDef& alias_def;
			evo::SmallVector<AttributeParams> attribute_params_info;
			SymbolProcTypeID aliased_type;
		};

		struct Return{
			const AST::Return& return_stmt;
			std::optional<SymbolProcTermInfoID>	value;
		};

		struct LabeledReturn{
			const AST::Return& return_stmt;
			std::optional<SymbolProcTermInfoID>	value;
		};

		struct Error{
			const AST::Error& error_stmt;
			std::optional<SymbolProcTermInfoID>	value;
		};

		struct Unreachable{
			const AST::Unreachable& unreachable_stmt;
			std::optional<SymbolProcTermInfoID>	message;
		};

		struct Break{
			const AST::Break& break_stmt;
		};

		struct Continue{
			const AST::Continue& continue_stmt;
		};

		struct Delete{
			const AST::Delete& delete_stmt;
			SymbolProcTermInfoID delete_expr;
		};


		struct BeginCondSet{
			const AST::Conditional& conditional;
		};

		struct BeginCond{
			const AST::Conditional& conditional;
			SymbolProcTermInfoID cond_expr;
		};

		struct EndCondSet{
			Token::ID close_brace;
		};

		struct BeginLocalWhenCond{
			const AST::WhenConditional& when_cond;
			SymbolProcTermInfoID cond_expr;
			SymbolProcInstructionIndex else_index;
		};

		struct EndLocalWhenCond{
			SymbolProcInstructionIndex end_index;
		};


		struct BeginLocalWhenSwitch{
			struct Case{
				evo::SmallVector<SymbolProcTermInfoID> values;
				SymbolProcInstructionIndex index;
			};

			const AST::WhenSwitch& when_switch;
			SymbolProcTermInfoID cond_expr;
			evo::SmallVector<AttributeParams> attribute_params_info;
			evo::SmallVector<Case> cases;
			SymbolProcInstructionIndex end_index;
		};

		struct EndLocalWhenSwitch{
			SymbolProcInstructionIndex end_index;
		};




		struct BeginWhile{
			const AST::While& while_stmt;
			SymbolProcTermInfoID cond_expr;
		};

		struct EndWhile{
			Token::ID close_brace;
		};


		struct BeginFor{
			const AST::For& for_stmt;
			evo::SmallVector<SymbolProcTermInfoID> iterables;
			evo::SmallVector<SymbolProcTypeID> types;
		};

		struct EndFor{
			Token::ID close_brace;
			bool has_else;
		};

		struct EndForElse{
			Token::ID close_brace;
		};



		struct BeginForUnroll{
			const AST::For& for_stmt;
			evo::SmallVector<SymbolProcTermInfoID> iterables;
		};

		struct ForUnrollCond{
			const AST::For& for_stmt;
			evo::SmallVector<SymbolProcTermInfoID> iterables;
			evo::SmallVector<SymbolProcTypeID> types;
			SymbolProcInstructionIndex end_index;

			ForUnrollCond(
				const AST::For& _for_stmt,
				evo::SmallVector<SymbolProcTermInfoID>&& _iterables,
				evo::SmallVector<SymbolProcTypeID>&& _types,
				SymbolProcInstructionIndex _end_index
			) : for_stmt(_for_stmt), iterables(std::move(_iterables)), types(std::move(_types)), end_index(_end_index){}

			[[nodiscard]] auto get_index() const -> size_t { return this->index; }
			auto next_index() const -> void { this->index += 1; }

			private:
				mutable size_t index = 0;
		};

		struct ForUnrollContinue{
			Token::ID close_brace;
			SymbolProcInstructionIndex cond_index;
		};

		struct EndForUnrollElse{
			Token::ID close_brace;
		};



		struct BeginSwitch{
			const AST::Switch& switch_stmt;
			evo::SmallVector<AttributeParams> attribute_params_info;
			SymbolProcTermInfoID cond;
			bool is_no_jump;
		};

		struct BeginCase{
			const AST::Switch::Case& switch_case;
			evo::SmallVector<SymbolProcTermInfoID> values;
			size_t index;
		};

		struct EndSwitch{
			const AST::Switch& switch_stmt;
		};


		struct WhenSwitch{
			struct Case{
				evo::SmallVector<SymbolProcTermInfoID> values;
				evo::SmallVector<SymbolProcID> symbol_scope; // SymbolProcBuilder::SymbolScope // TODO(FUTURE): needed?
			};

			const AST::WhenSwitch& when_switch_stmt;
			evo::SmallVector<AttributeParams> attribute_params_info;
			SymbolProcTermInfoID cond;
			evo::SmallVector<Case> cases;
		};



		struct BeginDefer{
			const AST::Defer& defer_stmt;
		};

		struct EndDefer{
			Token::ID close_brace;
		};


		struct BeginStmtBlock{
			const AST::Block& stmt_block;
		};

		struct EndStmtBlock{
			Token::ID close_brace;
		};



		struct FuncCall{
			const AST::FuncCall& func_call;
			SymbolProcTermInfoID target;
			evo::SmallVector<SymbolProcTermInfoID> template_args;
			evo::SmallVector<SymbolProcTermInfoID> args;
		};

		struct Assignment{
			const AST::Infix& infix;
			SymbolProcTermInfoID lhs;
			SymbolProcTermInfoID rhs;
			SymbolProcTermInfoID builtin_composite_expr_term_info_id;
		};

		struct AssignmentNew{
			const AST::Infix& infix;
			SymbolProcTermInfoID lhs;
			SymbolProcTypeID type_id;
			evo::SmallVector<SymbolProcTermInfoID> args;
		};

		struct AssignmentCopy{
			const AST::Infix& infix;
			SymbolProcTermInfoID lhs;
			SymbolProcTermInfoID target;
		};

		struct AssignmentMove{
			const AST::Infix& infix;
			SymbolProcTermInfoID lhs;
			SymbolProcTermInfoID target;
		};

		struct AssignmentForward{
			const AST::Infix& infix;
			SymbolProcTermInfoID lhs;
			SymbolProcTermInfoID target;
		};

		struct MultiAssign{
			const AST::MultiAssign& multi_assign;
			evo::SmallVector<std::optional<SymbolProcTermInfoID>> targets;
			SymbolProcTermInfoID value;
		};

		struct DiscardingAssignment{
			const AST::Infix& infix;
			SymbolProcTermInfoID rhs;
		};


		struct TryElseBegin{
			const AST::TryElse& try_else;
			SymbolProcTermInfoID func_call_target;
			evo::SmallVector<SymbolProcTermInfoID> func_call_template_args;
			evo::SmallVector<SymbolProcTermInfoID> func_call_args;
			evo::SmallVector<std::optional<SymbolProcTypeID>> except_param_types; // nullopt if `_`
		};

		struct TryElseEnd{
			const AST::TryElse& try_else;
		};



		struct BeginUnsafe{
			const AST::Unsafe& unsafe_stmt;
		};



		struct AsmStmt{
			struct Param{
				SymbolProcTypeID type_id;
				SymbolProcTermInfoID value;
			};

			const AST::Asm& asm_stmt;
			evo::SmallVector<Param> params;
			evo::SmallVector<AttributeParams> attribute_params_info;
		};



		//////////////////
		// misc expr

		struct TypeToTerm{
			SymbolProcTypeID from;
			SymbolProcTermInfoID to;
		};

		struct WaitOnSubSymbolProcDecl{
			SymbolProcID symbol_proc_id;
		};

		struct WaitOnSubSymbolProcDef{
			SymbolProcID symbol_proc_id;
		};

		template<bool IS_COMPTIME, bool ERRORS>
		struct FuncCallExpr{
			const AST::FuncCall& func_call;
			evo::SmallVector<SymbolProcTermInfoID> template_args;
			evo::SmallVector<SymbolProcTermInfoID> args;
			SymbolProcTermInfoID target;
			SymbolProcTermInfoID output;
		};

		struct ComptimeFuncCallRun{
			const AST::Node call_node;
			SymbolProcTermInfoID target;
			SymbolProcTermInfoID output;
			bool result_must_be_comptime;
		};

		enum class Language{
			PANTHER,
			C,
			CPP,
		};

		template<Language LANGUAGE>
		struct Import{
			const AST::FuncCall& func_call;
			SymbolProcTermInfoID location;
			SymbolProcTermInfoID output;
		};

		struct IsMacroDefined{
			const AST::FuncCall& func_call;
			SymbolProcTermInfoID c_family_module;
			SymbolProcTermInfoID macro_name;
			SymbolProcTermInfoID output;
		};

		struct MakeInitPtr{
			const AST::FuncCall& func_call;
			SymbolProcTermInfoID uninit_ptr;
			SymbolProcTermInfoID output;
		};

		struct ComptimeError{
			const AST::FuncCall& func_call;
			SymbolProcTermInfoID message;
		};

		struct ComptimeAssert{
			const AST::FuncCall& func_call;
			SymbolProcTermInfoID cond;
			std::optional<SymbolProcTermInfoID> message;
		};

		struct SetModuleName{
			const AST::FuncCall& func_call;
			SymbolProcTermInfoID name;
		};

		struct TemplateIntrinsicFuncCall{
			const AST::FuncCall& func_call;
			evo::SmallVector<SymbolProcTermInfoID> template_args;
			evo::SmallVector<SymbolProcTermInfoID> args;
			SymbolProcTermInfoID target;
		};

		template<bool IS_COMPTIME>
		struct TemplateIntrinsicFuncCallExpr{
			const AST::FuncCall& func_call;
			evo::SmallVector<SymbolProcTermInfoID> template_args;
			evo::SmallVector<SymbolProcTermInfoID> args;
			SymbolProcTermInfoID target;
			SymbolProcTermInfoID output;
		};


		template<bool IS_COMPTIME>
		struct Indexer{
			const AST::Indexer& indexer;
			SymbolProcTermInfoID target;
			SymbolProcTermInfoID output;
			evo::SmallVector<SymbolProcTermInfoID> indices;
		};


		struct TemplatedTerm{
			const AST::TemplatedExpr& templated_expr;
			SymbolProcTermInfoID base;
			evo::SmallVector<evo::Variant<SymbolProcTermInfoID, SymbolProcTypeID>> arguments;
			SymbolProcStructInstantiationID instantiation;
		};

		template<bool WAIT_FOR_DEF>
		struct TemplatedTermWait{
			const AST::TemplatedExpr& templated_expr;
			SymbolProcStructInstantiationID instantiation;
			SymbolProcTermInfoID output;
		};

		struct AddTemplateDeclInstantiationType{
			std::string_view ident;
		};


		struct SpecialMemberMode{
			enum class Value{
				NORMAL,
				NORMAL_ASSIGN,
				ERROR,
				ERROR_ASSIGN,
			};
			using enum class Value;

			constexpr SpecialMemberMode(Value value) : _value(value) {};
			[[nodiscard]] constexpr operator Value() { return this->_value; }

			[[nodiscard]] constexpr auto isAssignment() const -> bool {
				return this->_value == NORMAL_ASSIGN || this->_value == ERROR_ASSIGN;
			}

			[[nodiscard]] constexpr auto isError() const -> bool {
				return this->_value == ERROR || this->_value == ERROR_ASSIGN;
			}

			Value _value;
		};


		template<bool IS_COMPTIME>
		struct Copy{
			const AST::Prefix& prefix;
			SymbolProcTermInfoID target;
			SymbolProcTermInfoID output;
			SpecialMemberMode mode;
		};

		struct Move{
			const AST::Prefix& prefix;
			SymbolProcTermInfoID target;
			SymbolProcTermInfoID output;
			SpecialMemberMode mode;
		};

		struct Forward{
			const AST::Prefix& prefix;
			SymbolProcTermInfoID target;
			SymbolProcTermInfoID output;
			SpecialMemberMode mode;
		};

		struct AddrOf{
			const AST::Prefix& prefix;
			SymbolProcTermInfoID target;
			SymbolProcTermInfoID output;
		};

		template<bool IS_COMPTIME>
		struct PrefixNegate{
			const AST::Prefix& prefix;
			SymbolProcTermInfoID expr;
			SymbolProcTermInfoID output;
		};

		template<bool IS_COMPTIME>
		struct PrefixNot{
			const AST::Prefix& prefix;
			SymbolProcTermInfoID expr;
			SymbolProcTermInfoID output;
		};

		template<bool IS_COMPTIME>
		struct PrefixBitwiseNot{
			const AST::Prefix& prefix;
			SymbolProcTermInfoID expr;
			SymbolProcTermInfoID output;
		};

		template<bool IS_COMPTIME>
		struct Deref{
			const AST::Postfix& postfix;
			SymbolProcTermInfoID target;
			SymbolProcTermInfoID output;
		};

		template<bool IS_COMPTIME>
		struct Unwrap{
			const AST::Postfix& postfix;
			SymbolProcTermInfoID target;
			SymbolProcTermInfoID output;
		};

		struct PackExpansion{
			const AST::Postfix& postfix;
			SymbolProcTermInfoID target;
			SymbolProcTermInfoID output;
		};

		template<bool IS_COMPTIME>
		struct New{
			const AST::New& ast_new;
			SymbolProcTypeID type_id;
			SymbolProcTermInfoID output;
			evo::SmallVector<SymbolProcTermInfoID> args;
			std::optional<SymbolProcTermInfoID> assign_target;
			SpecialMemberMode mode;
		};

		struct ComptimeDefaultNewRun{
			const AST::Node ast_new_node;
			SymbolProcTermInfoID target;
			SymbolProcTermInfoID output;
		};

		template<bool IS_COMPTIME>
		struct ArrayInitNew{
			const AST::ArrayInitNew& array_init_new;
			SymbolProcTypeID type_id;
			SymbolProcTermInfoID output;
			evo::SmallVector<SymbolProcTermInfoID> values;
		};

		template<bool IS_COMPTIME>
		struct DesignatedInitNew{
			const AST::DesignatedInitNew& designated_init_new;
			SymbolProcTypeID type_id;
			SymbolProcTermInfoID output;
			evo::SmallVector<SymbolProcTermInfoID> member_init_exprs;
		};

		struct BeginTryElseExpr{
			const AST::TryElse& try_else;
			SymbolProcTermInfoID attempt_expr;
			SymbolProcTermInfoID output;
			evo::SmallVector<std::optional<SymbolProcTypeID>> except_param_types; // nullopt if `_`
		};

		struct EndTryElseExpr{
			const AST::TryElse& try_else;
		};

		struct PrepareTryHandler{
			const AST::TryCatch& try_catch;
			SymbolProcTermInfoID attempt_expr;
			SymbolProcTermInfoID output_except_params;
			evo::SmallVector<std::optional<SymbolProcTypeID>> except_param_types; // nullopt if `_`
		};

		struct TryCatchExpr{
			const AST::TryCatch& try_catch;
			SymbolProcTermInfoID attempt_expr;
			SymbolProcTermInfoID except_params;
			SymbolProcTermInfoID except_expr;
			SymbolProcTermInfoID output;
		};


		struct BeginUnsafeExpr{
			const AST::Unsafe& unsafe_expr;
		};


		struct AsmExpr{
			struct Param{
				SymbolProcTypeID type_id;
				SymbolProcTermInfoID value;
			};

			const AST::Asm& asm_expr;
			evo::SmallVector<Param> params;
			evo::SmallVector<AttributeParams> attribute_params_info;
			evo::SmallVector<SymbolProcTypeID> retTypes;
			SymbolProcTermInfoID output;
		};


		struct BeginExprBlock{
			const AST::Block& block;
			Token::ID label;
			evo::SmallVector<SymbolProcTypeID> output_types;
		};

		struct EndExprBlock{
			const AST::Block& block;
			SymbolProcTermInfoID output;
		};


		template<bool IS_COMPTIME>
		struct As{
			const AST::Infix& infix;
			SymbolProcTermInfoID expr;
			SymbolProcTypeID target_type;
			SymbolProcTermInfoID output;
		};

		template<bool IS_COMPTIME>
		struct OrElse{
			const AST::Infix& infix;
			SymbolProcTermInfoID lhs;
			SymbolProcTermInfoID rhs;
			SymbolProcTermInfoID output;
		};

		template<bool IS_COMPTIME>
		struct OptionalNullCheck{
			const AST::Infix& infix;
			SymbolProcTermInfoID lhs;
			SymbolProcTermInfoID output;
		};

		enum class MathInfixKind{
			COMPARATIVE,
			INTEGRAL_MATH,
			LOGICAL,
			BITWISE_LOGICAL,
			MATH,
			SHIFT,
		};

		template<bool IS_COMPTIME, MathInfixKind MATH_INFIX_KIND>
		struct MathInfix{
			const AST::Infix& infix;
			SymbolProcTermInfoID lhs;
			SymbolProcTermInfoID rhs;
			SymbolProcTermInfoID output;
		};



		struct ArrayConcat{
			const AST::Infix& infix;
			SymbolProcTermInfoID lhs;
			SymbolProcTermInfoID rhs;
			SymbolProcTermInfoID output;
		};


		template<bool IS_COMPTIME>
		struct Accessor{
			const AST::Infix& infix;
			SymbolProcTermInfoID lhs;
			Token::ID rhs_ident;
			SymbolProcTermInfoID output;
		};



		//////////////////
		// types

		struct PrimitiveType{
			const AST::Type& ast_type;
			SymbolProcTypeID output;
		};

		struct PrimitiveTypeTerm{
			const AST::Type& ast_type;
			SymbolProcTermInfoID output;
		};

		struct ArrayType{
			const AST::ArrayType& array_type;
			SymbolProcTypeID elem_type;
			evo::SmallVector<SymbolProcTermInfoID> dimensions;
			std::optional<SymbolProcTermInfoID> terminator;
			SymbolProcTermInfoID output;
		};

		struct ArrayRef{
			const AST::ArrayType& array_type;
			SymbolProcTypeID elem_type;
			evo::SmallVector<std::optional<SymbolProcTermInfoID>> dimensions;
			std::optional<SymbolProcTermInfoID> terminator;
			SymbolProcTermInfoID output;
		};


		struct FuncType{
			const AST::FuncType& func_type;
			evo::SmallVector<SymbolProcTypeID> types;
			evo::SmallVector<AttributeParams> attribute_params_info;
			SymbolProcTermInfoID output;
		};

		struct InterfaceMap{
			const AST::InterfaceMap& interface_map;
			std::optional<SymbolProcTypeID> underlying_type; // nullopt if polymorphic
			SymbolProcTypeID interface;
			SymbolProcTermInfoID output;
		};

		struct TypeIDConverter{
			const AST::TypeIDConverter& type_id_converter;
			SymbolProcTermInfoID expr;
			SymbolProcTermInfoID output;	
		};

		struct QualifiedType{
			const AST::Type& ast_type;
			SymbolProcTermInfoID base_type;
			SymbolProcTypeID output;
		};

		struct QualifiedTypeTerm{
			const AST::Type& ast_type;
			SymbolProcTermInfoID base_type;
			SymbolProcTermInfoID output;
		};

		struct BaseTypeIdent{
			Token::ID ident;
			SymbolProcTermInfoID output;
		};




		//////////////////
		// single token value

		template<bool NEEDS_DEF>
		struct Ident{
			Token::ID ident;
			SymbolProcTermInfoID output;
		};

		struct Intrinsic{
			Token::ID intrinsic;
			SymbolProcTermInfoID output;
		};

		template<bool NEEDS_DEF>
		struct TypeThis{
			Token::ID type_this;
			SymbolProcTermInfoID output;
		};

		struct Literal{
			Token::ID literal;
			SymbolProcTermInfoID output;
		};

		struct Uninit{
			Token::ID uninit_token;
			SymbolProcTermInfoID output;
		};

		struct Zeroinit{
			Token::ID zeroinit_token;
			SymbolProcTermInfoID output;
		};

		struct This{
			Token::ID this_token;
			SymbolProcTermInfoID output;
		};

		struct TypeDeducer{
			Token::ID type_deducer_token;
			SymbolProcTermInfoID output;
		};

		struct ExprDeducer{
			Token::ID expr_deducer_token;
			SymbolProcTermInfoID output;
		};




		enum class Kind{
			// misc symbol proc
			SUSPEND_SYMBOL_PROC,

			// stmts valid in global scope
			NON_LOCAL_VAR_DECL,
			NON_LOCAL_VAR_DEF,
			NON_LOCAL_VAR_DECL_DEF,
			NON_LOCAL_VAR_DELETE,
			WHEN_COND,
			ALIAS,
			ALIAS_TEMPLATE,
			STRUCT_DECL_INSTANTIATION,
			STRUCT_DECL,
			STRUCT_DEF,
			STRUCT_CREATED_SPECIAL_MEMBERS_PIR_IF_NEEDED,
			TEMPLATE_STRUCT_DECL,
			TEMPLATE_STRUCT_DEF,
			UNION_DECL,
			UNION_ADD_FIELDS,
			UNION_DEF,
			ENUM_DECL,
			ENUM_ADD_ENUMERATOR,
			ENUM_END_ENUMERATORS,
			ENUM_DEF,
			FUNC_DECL_EXTRACT_DEDUCERS,
			FUNC_DECL_INSTANTIATION,
			FUNC_DECL,
			FUNC_EXTERN,
			FUNC_DELETE_OVERLOAD,
			FUNC_POST_DECL_CHECKING_AND_SETUP,
			FUNC_BODY_SETUP,
			FUNC_DEF,
			FUNC_PREPARE_COMPTIME_PIR_IF_NEEDED,
			FUNC_COMPTIME_PIR_READY_IF_NEEDED,
			FUNC_RT_DIFF,
			TEMPLATE_FUNC_BEGIN,
			TEMPLATE_FUNC_SET_PARAM_IS_DEDUCER,
			TEMPLATE_FUNC_END,
			DELETED_SPECIAL_METHOD,
			FUNC_ALIAS_DEF,
			INTERFACE_PREPARE,
			INTERFACE_DECL,
			INTERFACE_DEF,
			INTERFACE_FUNC_DEF,
			DELETED_TYPE,
			INTERFACE_IMPL_DECL,
			INTERFACE_IN_DEF_IMPL_DECL,
			INTERFACE_DEDUCER_IMPL_INSTANTIATION_DECL,
			INTERFACE_IMPL_METHOD_LOOKUP,
			INTERFACE_IN_DEF_IMPL_METHOD,
			INTERFACE_IMPL_DEF,
			INTERFACE_IMPL_COMPTIME_PIR,
			INTERFACE_MEMBER,

			// stmt
			LOCAL_VAR,
			LOCAL_FUNC_ALIAS,
			LOCAL_ALIAS,
			RETURN,
			LABELED_RETURN,
			ERROR,
			UNREACHABLE,
			BREAK,
			CONTINUE,
			DELETE,
			BEGIN_COND_SET,
			BEGIN_COND,
			COND_NO_ELSE,
			COND_ELSE,
			END_COND,
			END_COND_SET,
			BEGIN_LOCAL_WHEN_COND,
			END_LOCAL_WHEN_COND,
			BEGIN_LOCAL_WHEN_SWITCH,
			END_LOCAL_WHEN_SWITCH,
			BEGIN_WHILE,
			END_WHILE,
			BEGIN_FOR,
			END_FOR,
			END_FOR_ELSE,
			BEGIN_FOR_UNROLL,
			FOR_UNROLL_COND,
			FOR_UNROLL_CONTINUE,
			END_FOR_UNROLL_ELSE,
			BEGIN_SWITCH,
			BEGIN_CASE,
			END_CASE,
			END_SWITCH,
			WHEN_SWITCH,
			BEGIN_DEFER,
			END_DEFER,
			BEGIN_STMT_BLOCK,
			END_STMT_BLOCK,
			FUNC_CALL,
			ASSIGNMENT,
			ASSIGNMENT_NEW,
			ASSIGNMENT_COPY,
			ASSIGNMENT_MOVE,
			ASSIGNMENT_FORWARD,
			MULTI_ASSIGN,
			DISCARDING_ASSIGNMENT,
			TRY_ELSE_BEGIN,
			TRY_ELSE_END,
			BEGIN_UNSAFE,
			END_UNSAFE,
			ASM_STMT,

			// misc expr
			TYPE_TO_TERM,
			REQUIRE_THIS_DEF,
			WAIT_ON_SUB_SYMBOL_PROC_DECL,
			WAIT_ON_SUB_SYMBOL_PROC_DEF,
			FUNC_CALL_EXPR_COMPTIME_ERRORS,
			FUNC_CALL_EXPR_COMPTIME,
			FUNC_CALL_EXPR_ERRORS,
			FUNC_CALL_EXPR,
			COMPTIME_FUNC_CALL_RUN,
			IMPORT_PANTHER,
			IMPORT_C,
			IMPORT_CPP,
			IS_MACRO_DEFINED,
			MAKE_INIT_PTR,
			COMPTIME_ERROR,
			COMPTIME_ASSERT,
			SET_MODULE_NAME,
			TEMPLATE_INTRINSIC_FUNC_CALL,
			TEMPLATE_INTRINSIC_FUNC_CALL_EXPR_COMPTIME,
			TEMPLATE_INTRINSIC_FUNC_CALL_EXPR,
			INDEXER_COMPTIME,
			INDEXER,
			TEMPLATED_TERM,
			TEMPLATED_TERM_WAIT_FOR_DEF,
			TEMPLATED_TERM_WAIT_FOR_DECL,
			PUSH_TEMPLATE_DECL_INSTANTIATION_TYPES_SCOPE,
			POP_TEMPLATE_DECL_INSTANTIATION_TYPES_SCOPE,
			ADD_TEMPLATE_DECL_INSTANTIATION_TYPE,
			COMPTIME_COPY,
			COPY,
			MOVE,
			FORWARD,
			ADDR_OF,
			PREFIX_NEGATE_COMPTIME,
			PREFIX_NEGATE,
			PREFIX_NOT_COMPTIME,
			PREFIX_NOT,
			PREFIX_BITWISE_NOT_COMPTIME,
			PREFIX_BITWISE_NOT,
			DEREF_COMPTIME,
			DEREF,
			UNWRAP_COMPTIME,
			UNWRAP,
			PACK_EXPANSION,
			NEW_COMPTIME,
			NEW,
			COMPTIME_DEFAULT_NEW_RUN,
			ARRAY_INIT_NEW_COMPTIME,
			ARRAY_INIT_NEW,
			DESIGNATED_INIT_NEW_COMPTIME,
			DESIGNATED_INIT_NEW,
			BEGIN_TRY_ELSE_EXPR,
			END_TRY_ELSE_EXPR,
			PREPARE_TRY_HANDLER,
			TRY_CATCH_EXPR,
			BEGIN_UNSAFE_EXPR,
			END_UNSAFE_EXPR,
			ASM_EXPR,
			BEGIN_EXPR_BLOCK,
			END_EXPR_BLOCK,
			AS_COMPTIME,
			AS,
			OR_ELSE_COMPTIME,
			OR_ELSE,
			OPTIONAL_NULL_CHECK_COMPTIME,
			OPTIONAL_NULL_CHECK,
			MATH_INFIX_COMPTIME_COMPARATIVE,
			MATH_INFIX_COMPTIME_MATH,
			MATH_INFIX_COMPTIME_INTEGRAL_MATH,
			MATH_INFIX_COMPTIME_LOGICAL,
			MATH_INFIX_COMPTIME_BITWISE_LOGICAL,
			MATH_INFIX_COMPTIME_SHIFT,
			MATH_INFIX_COMPARATIVE,
			MATH_INFIX_MATH,
			MATH_INFIX_INTEGRAL_MATH,
			MATH_INFIX_LOGICAL,
			MATH_INFIX_BITWISE_LOGICAL,
			MATH_INFIX_SHIFT,
			ARRAY_CONCAT,
			COMPTIME_ACCESSOR,
			ACCESSOR,

			// types
			PRIMITIVE_TYPE,
			PRIMITIVE_TYPE_TERM,
			ARRAY_TYPE,
			ARRAY_REF,
			FUNC_TYPE,
			INTERFACE_MAP,
			TYPE_ID_CONVERTER,
			QUALIFIED_TYPE,
			QUALIFIED_TYPE_TERM,
			BASE_TYPE_IDENT,

			// single token value
			IDENT_NEEDS_DEF,
			IDENT,
			INTRINSIC,
			TYPE_THIS_NEEDS_DEF,
			TYPE_THIS,
			LITERAL,
			UNINIT,
			ZEROINIT,
			THIS,
			TYPE_DEDUCER,
			EXPR_DEDUCER,
		};


		SymbolProcInstruction(Kind instr_kind, uint32_t index) : _kind(instr_kind), _index(index) {}



		[[nodiscard]] auto kind() const -> Kind { return this->_kind; }



		private:
			Kind _kind;
			uint32_t _index;

			friend class SymbolProcManager;
			friend class SymbolProcBuilder;
	};



	class SymbolProc{
		public:
			using ID = SymbolProcID;
			using Instruction = SymbolProcInstruction;
			using TermInfoID = SymbolProcTermInfoID;
			using StructInstantiationID = SymbolProcStructInstantiationID;
			using TypeID = SymbolProcTypeID;
			using InstructionIndex = SymbolProcInstructionIndex;

			using Namespace = SymbolProcNamespace;

			enum class Status{
				WAITING,
				SUSPENDED,
				IN_DEF_DEDUCER_IMPL_METHOD,
				IN_QUEUE,
				WORKING,
				PASSED_ON_BY_WHEN,
				SKIPPED_NON_TEMPLATE_DEPENDENT,
				ERRORED,
				DONE,
			};
			
		public:
			SymbolProc(AST::Node node, SourceID _source_id, std::string_view _ident, SymbolProc* _parent)
				: ast_node(node), source_id(_source_id), ident(_ident), parent(_parent) {}
			~SymbolProc() = default;

			SymbolProc(const SymbolProc&) = delete;
			SymbolProc(SymbolProc&&) = delete;

			[[nodiscard]] auto getID() const -> ID { return this->this_id; }
			[[nodiscard]] auto getASTNode() const -> AST::Node { return this->ast_node; }
			[[nodiscard]] auto getSourceID() const -> SourceID { return this->source_id; }
			[[nodiscard]] auto getIdent() const -> std::string_view { return this->ident; }
			[[nodiscard]] auto isLocalSymbol() const -> bool { return this->is_local_symbol; }

			[[nodiscard]] auto isPriority() const -> bool { return this->is_always_priority; }


			[[nodiscard]] auto getInstruction() const -> const Instruction& {
				return this->instructions[this->inst_index];
			}
			auto nextInstruction() -> void {
				evo::debugAssert(this->isAtEnd() == false, "Symbol proc is already at end");
				evo::debugAssert(
					this->isTemplateSubSymbol() == false, "Cannot get next instruction of template sub-symbol"
				);
				this->inst_index += 1;
			}

			auto setInstructionIndex(InstructionIndex new_index) -> void {
				evo::debugAssert(
					this->isTemplateSubSymbol() == false, "Cannot change the instruction index of template sub-symbol"
				);
				this->inst_index = size_t(new_index.get());
			}

			[[nodiscard]] auto isAtEnd() const -> bool {
				return this->inst_index >= this->instructions.size();
			}

			auto setIsTemplateSubSymbol() -> void { this->inst_index = std::numeric_limits<size_t>::max(); }
			[[nodiscard]] auto isTemplateSubSymbol() const -> bool {
				return this->inst_index == std::numeric_limits<size_t>::max();
			}

			[[nodiscard]] auto isSkippedNonTemplateDependent() const -> bool {
				return this->status.load() == Status::SKIPPED_NON_TEMPLATE_DEPENDENT;
			}



			[[nodiscard]] auto isDeclDone() const -> bool {
				const auto lock = std::scoped_lock( // TODO(PERF): needed to take all of these locks?
					this->waiting_for_lock, this->decl_waited_on_lock, this->def_waited_on_lock
				);
				return this->decl_done;
			}

			[[nodiscard]] auto isPIRDeclDone() const -> bool {
				const auto lock = std::scoped_lock(this->waiting_for_lock, this->pir_decl_waited_on_lock);
				return this->pir_decl_done;
			}

			[[nodiscard]] auto isDefDone() const -> bool {
				const auto lock = std::scoped_lock( // TODO(PERF): needed to take all of these locks?
					this->waiting_for_lock, this->decl_waited_on_lock, this->def_waited_on_lock
				);
				return this->def_done;
			}

			[[nodiscard]] auto isPIRDefDone() const -> bool {
				const auto lock = std::scoped_lock(this->waiting_for_lock, this->pir_def_waited_on_lock);
				return this->pir_def_done;
			}

			[[nodiscard]] auto hasErrored() const -> bool {
				const auto lock = std::scoped_lock(this->waiting_for_lock);
				return this->hasErroredNoLock();
			}

			[[nodiscard]] auto hasErroredNoLock() const -> bool {
				return this->status == Status::ERRORED;
			}

			[[nodiscard]] auto passedOnByWhen() const -> bool {
				// const auto lock = std::scoped_lock(this->waiting_for_lock); // TODO(FUTURE): is this needed?
				return this->status.load(std::memory_order::relaxed) == Status::PASSED_ON_BY_WHEN;
			}

			

			[[nodiscard]] auto isWaiting() const -> bool {
				const auto lock = std::scoped_lock(this->waiting_for_lock);
				return this->waiting_for.empty() == false;
			}

			[[nodiscard]] auto isReadyToBeAddedToWorkQueue() const -> bool {
				return this->isWaiting() == false
					&& this->isTemplateSubSymbol() == false
					&& this->isSkippedNonTemplateDependent() == false
					&& this->is_local_symbol == false;
			}

			// this should be called after starting to wait
			[[nodiscard]] auto shouldContinueRunning() -> bool {
				evo::debugAssert(this->status == Status::WORKING, "only should call this func if being worked on");
				const auto lock = std::scoped_lock(this->waiting_for_lock);
				const bool is_waiting = this->waiting_for.empty() == false;
				// if(is_waiting){ this->status = Status::WAITING; }
				return is_waiting == false;
			}



			auto setStatusWaiting() -> void {
				#if defined(PCIT_CONFIG_DEBUG)
					Status old_status = Status::WORKING;
					evo::debugAssert(
						this->status.compare_exchange_strong(old_status, Status::WAITING),
						"Can only set `WAITING` if status is `WORKING` (symbol: {})",
						this->ident
					);

				#else
					this->status = Status::WAITING;
				#endif
			}

			auto setStatusInQueue() -> void {
				#if defined(PCIT_CONFIG_DEBUG)
					evo::debugAssert(this->waiting_for.empty(), "Cannot set status `IN_QUEUE` if waiting");

					const Status old_status = this->status.exchange(Status::IN_QUEUE);
					evo::debugAssert(
						old_status == Status::WAITING || old_status == Status::SUSPENDED,
						"Can only set `IN_QUEUE` (with this method) if status is `WAITING` or `SUSPENDED` (symbol: {})",
						this->ident
					);

				#else
					this->status = Status::IN_QUEUE;
				#endif
			}

			// returns true if should be added to queue
			auto setStatusInQueueIfNotAlreadyDone() -> bool {
				Status old_status = Status::WAITING;
				const bool was_waiting = this->status.compare_exchange_strong(old_status, Status::IN_QUEUE);

				evo::debugAssert(
					was_waiting || old_status == Status::DONE,
					"Can only set `IN_QUEUE` (with this method) if status is `WAITING` or `DONE` (symbol: {})",
					this->ident
				);

				return was_waiting;
			}


			auto setStatusWorking() -> void {
				#if defined(PCIT_CONFIG_DEBUG)
					Status old_status = Status::IN_QUEUE;
					evo::debugAssert(
						this->status.compare_exchange_strong(old_status, Status::WORKING),
						"Can only set `WORKING` if status is `IN_QUEUE` (symbol: {})",
						this->ident
					);

				#else
					this->status = Status::WORKING;
				#endif
			}

			auto setStatusSuspended() -> void {
				#if defined(PCIT_CONFIG_DEBUG)
					Status old_status = Status::WORKING;
					evo::debugAssert(
						this->status.compare_exchange_strong(old_status, Status::SUSPENDED),
						"Can only set `SUSPENDED` if status is `WORKING` (symbol: {})",
						this->ident
					);

				#else
					this->status = Status::SUSPENDED;
				#endif
			}

			auto setStatusInDefDeducerImplMethod() -> void {
				#if defined(PCIT_CONFIG_DEBUG)
					Status old_status = Status::WAITING;
					evo::debugAssert(
						this->status.compare_exchange_strong(old_status, Status::IN_DEF_DEDUCER_IMPL_METHOD),
						"Can only set `IN_DEF_DEDUCER_IMPL_METHOD` if status is `WAITING` (symbol: {})",
						this->ident
					);

				#else
					this->status = Status::IN_DEF_DEDUCER_IMPL_METHOD;
				#endif
			}

			auto setStatusPassedOnByWhen() -> void {
				#if defined(PCIT_CONFIG_DEBUG)
					Status old_status = Status::WAITING;
					evo::debugAssert(
						this->status.compare_exchange_strong(old_status, Status::PASSED_ON_BY_WHEN),
						"Can only set `PASSED_ON_BY_WHEN` if status is `WAITING` (symbol: {})",
						this->ident
					);

				#else
					this->status = Status::PASSED_ON_BY_WHEN;
				#endif
			}

			auto setStatusErrored() -> void { this->status = Status::ERRORED; }
			auto setStatusDone() -> void { this->status = Status::DONE; }


			// returns `true` if unsuspended
			auto unsuspendIfNeeded() -> bool {
				Status old_status = Status::SUSPENDED;
				const bool was_suspended = this->status.compare_exchange_strong(old_status, Status::IN_QUEUE);
				return was_suspended;
			}




			enum class WaitOnResult{
				NOT_NEEDED,
				WAITING_UNSUSPEND,
				WAITING,
				WAS_ERRORED,
				WAS_PASSED_ON_BY_WHEN,
				CIRCULAR_DEP_DETECTED,
				IS_TEMPLATE_SUB_SYMBOL,
			};

			auto waitOnDeclIfNeeded(ID id, class Context& context) -> WaitOnResult;
			auto waitOnPIRDeclIfNeeded(ID id, class Context& context) -> WaitOnResult;
			auto waitOnDefIfNeeded(ID id, class Context& context) -> WaitOnResult;
			auto waitOnPIRDefIfNeeded(ID id, class Context& context) -> WaitOnResult;




			enum class BuiltinSymbolKind{
				PANIC,
				ARRAY_ITERABLE,
				ARRAY_ITERABLE_RT,
				ARRAY_ITERABLE_CT,
				ARRAY_REF_ITERABLE_REF,
				ARRAY_REF_ITERABLE_REF_RT,
				ARRAY_REF_ITERABLE_REF_CT,
				ARRAY_MUT_REF_ITERABLE_MUT_REF,
				ARRAY_MUT_REF_ITERABLE_MUT_REF_RT,
				ARRAY_MUT_REF_ITERABLE_MUT_REF_CT,

				_LAST_ = ARRAY_MUT_REF_ITERABLE_MUT_REF_CT,
			};


		private:
			enum class DependencyKind{
				DECL,
				DEF,
				PIR_DEF,
			};

			[[nodiscard]] auto detect_circular_dependency(
				ID id, class Context& context, DependencyKind initial_dependency_kind
			) const -> evo::Result<>;

			auto emit_diagnostic_on_circular_dependency(
				ID id, class Context& constext, DependencyKind initial_dependency_kind
			) const -> void;

		private:
			AST::Node ast_node;
			ID this_id = ID::dummy();
			SourceID source_id;
			std::string_view ident; // empty if symbol doesn't have an ident
									// 	(is when cond, func call, or operator function)
			SymbolProc* parent; // nullptr means no parent

			bool is_always_priority = false;
			std::optional<BuiltinSymbolKind> builtin_symbol_proc_kind;

			evo::StepVector<Instruction> instructions{};

			evo::SmallVector<Diagnostic::Location> instantiation_locations{};


			struct StructInstantiationInfo{
				evo::Variant<
					const BaseType::StructTemplate::Instantiation*,
					const BaseType::AliasTemplate::Instantiation*,
					BaseType::StructTemplateDeducer::ID,
					BaseType::AliasTemplateDeducer::ID
				> id;
				bool requires_pub;
			};

			// TODO(PERF): optimize the memory usage here?
			evo::StepVector<std::optional<TermInfo>> term_infos{};
			evo::SmallVector<std::optional<TypeInfo::VoidableID>> type_ids{};
			evo::SmallVector<std::optional<StructInstantiationInfo>> struct_instantiations{};


			std::atomic<bool> is_waiting_for_builtin = false;
			evo::SmallVector<ID> waiting_for{};
			mutable evo::SpinLock waiting_for_lock{};

			evo::SmallVector<ID> decl_waited_on_by{};
			mutable evo::SpinLock decl_waited_on_lock{};

			evo::SmallVector<ID> pir_decl_waited_on_by{};
			mutable evo::SpinLock pir_decl_waited_on_lock{};

			evo::SmallVector<ID> def_waited_on_by{};
			mutable evo::SpinLock def_waited_on_lock{};

			evo::SmallVector<ID> pir_def_waited_on_by{};
			mutable evo::SpinLock pir_def_waited_on_lock{};


			struct StructSpecialMemberFuncs{
				std::optional<sema::Func::ID> init_func{};
				std::optional<sema::Func::ID> delete_func{};
				std::optional<sema::Func::ID> copy_func{};
				std::optional<sema::Func::ID> move_func{};
			};

			using DataStackItem = evo::Variant<StructSpecialMemberFuncs>;
			std::stack<DataStackItem, evo::StepVector<DataStackItem>> data_stack{};



			struct NonLocalVarInfo{
				evo::Variant<sema::GlobalVar::ID, uint32_t> sema_id; // uint32_t is for member index
				                                                     //  (invalid after struct def)
				size_t unsafe_expr_depth = 0;


				[[nodiscard]] auto is_in_unsafe_expr() const -> bool { return this->unsafe_expr_depth > 0; }
			};


			struct WhenCondInfo{
				evo::SmallVector<SymbolProcID> then_ids;
				evo::SmallVector<SymbolProcID> else_ids;
			};

			struct WhenSwitchInfo{
				evo::ArrayProxy<Instruction::WhenSwitch::Case> cases;
			};

			struct AliasInfo{
				BaseType::Alias::ID alias_id;
			};

			struct StructInfo{
				BaseType::StructTemplate::Instantiation* instantiation = nullptr;
				evo::SmallVector<SymbolProcID> stmts{};
				Namespace member_symbols{};
				BaseType::Struct::ID struct_id = BaseType::Struct::ID::dummy();
			};

			struct UnionInfo{
				evo::SmallVector<SymbolProcID> stmts{};
				Namespace member_symbols{};
				BaseType::Union::ID union_id = BaseType::Union::ID::dummy();
			};

			struct EnumInfo{
				evo::SmallVector<SymbolProcID> stmts{};
				Namespace member_symbols{};
				BaseType::Enum::ID enum_id = BaseType::Enum::ID::dummy();
				core::GenericInt enumerator_value_counter = core::GenericInt(1, 0);
				std::optional<TypeInfo::ID> underlying_type_info_id{};
				unsigned underlying_bits = 0;
				bool adding_enumerators = true;
			};

			struct FuncInfo{
				std::stack<sema::Stmt, evo::SmallVector<sema::Stmt, 16>> subscopes{};

				evo::SmallVector<std::optional<TypeInfo::ID>> param_type_to_check_if_is_copy{};
				evo::SmallVector<sema::Param::ID> actual_variadic_params{};
				evo::SmallVector<sema::ReturnParam::ID> return_params{};
				evo::SmallVector<sema::ErrorReturnParam::ID> error_return_params{};

				sema::TemplatedFunc::Instantiation* instantiation = nullptr;
				evo::SmallVector<std::optional<TypeInfo::ID>> instantiation_param_arg_types{};

				std::optional<sema::Func::ID> flipped_version{};

				// Only needed if the func is comptime
				std::unordered_set<sema::Func::ID> dependent_funcs{};
				std::unordered_set<sema::GlobalVar::ID> dependent_vars{};
				std::unordered_set<const BaseType::Interface::Impl*> dependent_impls{};
				bool depends_on_panic = false;

				size_t unsafe_expr_depth = 0;
				size_t defer_depth = 0;

				bool currently_rt_diff = false;
				bool is_constructor = false;


				[[nodiscard]] auto is_in_unsafe_expr() const -> bool { return this->unsafe_expr_depth > 0; }
				[[nodiscard]] auto is_in_defer() const -> bool { return this->defer_depth > 0; }
				[[nodiscard]] auto constructor_ret_param() const -> sema::ReturnParam::ID {
					evo::debugAssert(this->is_constructor, "not in a constructor");
					return this->return_params[0];
				}
			};

			struct TemplateFuncInfo{
				sema::TemplatedFunc::ID templated_func_id;
				sema::TemplatedFunc& templated_func;
			};

			struct InterfaceImplInfo{
				struct ParentTypeInfo{
					SymbolProcNamespace& namespaced_members;
					sema::ScopeLevel& scope_level;
					SourceID source_id;
				};

				BaseType::Interface::ID target_interface_id;
				BaseType::Interface& target_interface;
				evo::Variant<ParentTypeInfo, TypeInfo::ID> type_info;
				evo::Variant<BaseType::Interface::Impl*, BaseType::Interface::DeducerImpl*> interface_impl;
				evo::SmallVector<evo::Variant<TermInfo, BaseType::Interface::Impl::InterfaceMember>> targets{};
			};

			using ExtraInfo = evo::Variant<
				std::monostate,
				NonLocalVarInfo,
				WhenCondInfo,
				WhenSwitchInfo,
				AliasInfo,
				StructInfo,
				UnionInfo,
				EnumInfo,
				FuncInfo,
				TemplateFuncInfo,
				InterfaceImplInfo
			>;
			ExtraInfo extra_info{};

			std::optional<sema::ScopeManager::Scope::ID> sema_scope_id{};


			size_t inst_index = 0;
			bool is_local_symbol = false;
			std::atomic<bool> decl_done = false;
			std::atomic<bool> def_done = false;
			std::atomic<bool> pir_decl_done = false;
			std::atomic<bool> pir_def_done = false;

			std::atomic<Status> status = Status::WAITING; // if changing this, probably get the lock `waiting_for_lock`

			friend class SymbolProcBuilder;
			friend class SymbolProcManager;
			friend class SemanticAnalyzer;
			friend class Context;
	};


}

