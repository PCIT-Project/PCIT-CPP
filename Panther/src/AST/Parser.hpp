////////////////////////////////////////////////////////////////////////////////////
//                                                                                //
// Part of PCIT-CPP, under the Apache License v2.0 with LLVM and PCIT exceptions. //
// You may not use this file except in compliance with the License.               //
// See `https://github.com/PCIT-Project/PCIT-CPP/blob/main/LICENSE`for info.      //
//                                                                                //
////////////////////////////////////////////////////////////////////////////////////


#pragma once

#include <stack>

#include <Evo.hpp>
#include <PCIT_core.hpp>

#include "../../include/Context.hpp"
#include "../../include/AST/AST.hpp"
#include "../../include/source/source_data.hpp"
#include "./TokenReader.hpp"


namespace pcit::panther{


	class Parser{
		public:
			Parser(Context& _context, Source::ID source_id) :
				context(_context),
				source(this->context.getSourceManager()[source_id]),
				reader(this->source.getTokenBuffer())
				{}

			~Parser() = default;


			[[nodiscard]] auto parse() -> evo::Result<>;


		private:
			class Result{
				public:
					enum class Code{
						SUCCESS,
						WRONG_TYPE,
						ERROR,
					};

				public:
					Result(Code res_code) : result_code(res_code) {
						evo::debugAssert(this->result_code != Code::SUCCESS, "Incorrect constructor for this code");
					}
					Result(AST::Node val) : result_code(Code::SUCCESS), node(val) {}

					// Result(const Result& rhs) = default;

					~Result() = default;

					[[nodiscard]] auto code() const -> Code { return this->result_code; }
					[[nodiscard]] auto value() const -> const AST::Node& {
						evo::debugAssert(
							this->result_code == Code::SUCCESS,
							"Attempted to get value from result that has no value"
						);
						return this->node;
					}
			
				private:
					Code result_code;

					struct DummyData{ evo::byte dummy_data[1]; };

					union { // hack to allow for the node to be unitialized
						DummyData dummy_data;
						AST::Node node;
					};
			};
			static_assert(std::is_trivially_copyable_v<Result>, "Result is not trivially copyable");


			[[nodiscard]] auto parse_stmt() -> Result;

			template<AST::VarDef::Kind VAR_DEF_KIND>
			[[nodiscard]] auto parse_var_def() -> Result;

			template<bool MUST_HAVE_BODY>
			[[nodiscard]] auto parse_func_def() -> Result;

			[[nodiscard]] auto parse_type_def() -> Result;
			[[nodiscard]] auto parse_struct_def(const AST::Node& ident) -> Result;
			[[nodiscard]] auto parse_union_def(const AST::Node& ident) -> Result;
			[[nodiscard]] auto parse_enum_def(const AST::Node& ident) -> Result;
			[[nodiscard]] auto parse_type_alias(const AST::Node& ident) -> Result;
			[[nodiscard]] auto parse_interface_def(const AST::Node& ident) -> Result;
			[[nodiscard]] auto parse_deleted_type_def(const AST::Node& ident) -> Result;
			template<bool ALLOW_METHOD_IDENTS> [[nodiscard]] auto parse_interface_impl() -> Result;
			[[nodiscard]] auto parse_interface_member() -> Result;
			[[nodiscard]] auto parse_return() -> Result;
			[[nodiscard]] auto parse_error() -> Result;
			[[nodiscard]] auto parse_unreachable() -> Result;
			[[nodiscard]] auto parse_break() -> Result;
			[[nodiscard]] auto parse_continue() -> Result;
			[[nodiscard]] auto parse_delete() -> Result;
			template<bool IS_WHEN> [[nodiscard]] auto parse_conditional() -> Result;
			[[nodiscard]] auto parse_while() -> Result;
			[[nodiscard]] auto parse_for() -> Result;
			template<bool IS_WHEN> [[nodiscard]] auto parse_switch() -> Result;
			template<bool IS_ERROR_DEFER> [[nodiscard]] auto parse_defer() -> Result;
			[[nodiscard]] auto parse_try_stmt() -> Result;
			[[nodiscard]] auto parse_unsafe() -> Result;
			template<bool IS_STMT> [[nodiscard]] auto parse_asm() -> Result;

			[[nodiscard]] auto parse_assignment() -> Result;


			enum class BlockLabelRequirement{
				REQUIRED,
				NOT_ALLOWED,
				OPTIONAL,
			};
			// TODO(PERF): make label_requirement template?
			[[nodiscard]] auto parse_block(BlockLabelRequirement label_requirement) -> Result;

			
			enum class TypeKind{
				EXPLICIT,
				EXPLICIT_MAYBE_DEDUCER, // includes named deducers
				EXPLICIT_MAYBE_ANONYMOUS_DEDUCER, // doesn't include named deducers
				AS_TYPE,
				TEMPLATE_ARG,
				TEMPLATE_ARG_MAYBE_DEDUCER, // includes named deducers
				TEMPLATE_ARG_MAYBE_ANONYMOUS_DEDUCER, // doesn't include named deducers
			};
			[[nodiscard]] consteval static auto get_sub_type_kind(TypeKind type_kind) -> TypeKind {
				switch(type_kind){
					case TypeKind::EXPLICIT:
						return TypeKind::EXPLICIT;

					case TypeKind::EXPLICIT_MAYBE_DEDUCER:
						return TypeKind::EXPLICIT_MAYBE_DEDUCER;

					case TypeKind::EXPLICIT_MAYBE_ANONYMOUS_DEDUCER:
						return TypeKind::EXPLICIT_MAYBE_ANONYMOUS_DEDUCER;

					case TypeKind::AS_TYPE:
						return TypeKind::EXPLICIT;

					case TypeKind::TEMPLATE_ARG:
						return TypeKind::EXPLICIT;

					case TypeKind::TEMPLATE_ARG_MAYBE_DEDUCER:
						return TypeKind::EXPLICIT_MAYBE_DEDUCER;

					case TypeKind::TEMPLATE_ARG_MAYBE_ANONYMOUS_DEDUCER:
						return TypeKind::EXPLICIT_MAYBE_ANONYMOUS_DEDUCER;
				}
			}

			template<TypeKind KIND>
			[[nodiscard]] auto parse_type() -> Result;

			[[nodiscard]] auto parse_expr() -> Result;
			[[nodiscard]] auto parse_sub_expr() -> Result;
			[[nodiscard]] auto parse_infix_expr() -> Result;
			[[nodiscard]] auto parse_infix_expr_impl(AST::Node lhs, int prec_level) -> Result;
			[[nodiscard]] auto parse_prefix_expr() -> Result;
			[[nodiscard]] auto parse_new_expr() -> Result;
			[[nodiscard]] auto parse_try_expr() -> Result;

			enum class TermKind{
				EXPLICIT_TYPE,
				EXPLICIT_TYPE_MAYBE_DEDUCER, // includes named deducers
				EXPLICIT_TYPE_MAYBE_ANONYMOUS_DEDUCER, // doesn't include named deducers
				AS_TYPE,
				EXPR,
				TEMPLATE_ARG,
				TEMPLATE_ARG_MAYBE_DEDUCER, // includes named deducers
				TEMPLATE_ARG_MAYBE_ANONYMOUS_DEDUCER, // doesn't include named deducers
			};
			template<TermKind TERM_KIND>
			[[nodiscard]] auto parse_term() -> Result; 
			[[nodiscard]] auto parse_term_stmt() -> Result;
			[[nodiscard]] auto parse_encapsulated_expr() -> Result;
			[[nodiscard]] auto parse_atom() -> Result;

			[[nodiscard]] auto parse_attribute_block() -> Result;
			[[nodiscard]] auto parse_ident() -> Result;
			[[nodiscard]] auto parse_intrinsic() -> Result;
			[[nodiscard]] auto parse_type_this() -> Result;
			[[nodiscard]] auto parse_literal() -> Result;
			[[nodiscard]] auto parse_uninit() -> Result;
			[[nodiscard]] auto parse_zeroinit() -> Result;
			[[nodiscard]] auto parse_this() -> Result;


			[[nodiscard]] auto parse_template_pack() -> Result;

			struct FuncParams{
				evo::SmallVector<AST::FuncDef::Param> params;
				bool is_variadic;
			};
			[[nodiscard]] auto parse_func_params() -> evo::Result<FuncParams>;

			template<bool ALLOW_RETURN_DEDUCERS>
			[[nodiscard]] auto parse_func_returns() -> evo::Result<evo::SmallVector<AST::FuncDef::Return>>;
			
			[[nodiscard]] auto parse_func_error_returns() -> evo::Result<evo::SmallVector<AST::FuncDef::Return>>;
			[[nodiscard]] auto parse_func_call_args() -> evo::Result<evo::SmallVector<AST::FuncCall::Arg>>;
			[[nodiscard]] auto parse_array_init() -> evo::Result<evo::SmallVector<AST::Node>>;
			[[nodiscard]] auto parse_designated_init()
				-> evo::Result<evo::SmallVector<AST::DesignatedInitNew::MemberInit>>;


			///////////////////////////////////
			// checking

			auto expected_but_got(
				std::string_view expected_str, Token::ID got_token, evo::SmallVector<Diagnostic::Info>&& infos = {}
			) -> void;

			[[nodiscard]] auto check_result(const Result& result, std::string_view location_str) -> evo::Result<>;

			[[nodiscard]] auto assert_token(Token::Kind kind) -> evo::Result<>;
			[[nodiscard]] auto expect_token(Token::Kind kind, std::string_view location_str) -> evo::Result<>;

			[[nodiscard]] auto expect_num_left(size_t num) -> evo::Result<>;
			[[nodiscard]] auto check_num_left(size_t num) -> bool;
			[[nodiscard]] auto unexpected_eof() -> void;


		private:
			Context& context;
			Source& source;

			TokenReader reader;
	};


	[[nodiscard]] inline auto parse(Context& context, Source::ID source_id) -> evo::Result<> {
		auto parser = Parser(context, source_id);
		return parser.parse();
	}


}
