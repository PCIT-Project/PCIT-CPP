////////////////////////////////////////////////////////////////////////////////////
//                                                                                //
// Part of PCIT-CPP, under the Apache License v2.0 with LLVM and PCIT exceptions. //
// You may not use this file except in compliance with the License.               //
// See `https://github.com/PCIT-Project/PCIT-CPP/blob/main/LICENSE`for info.      //
//                                                                                //
////////////////////////////////////////////////////////////////////////////////////


#include "./Parser.hpp"



namespace pcit::panther{
	

	auto Parser::parse() -> evo::Result<> {
		auto timer = this->context.getTimers().parsing.start();
		EVO_DEFER([&](){ timer.stop(); });

		EVO_DEFER([&](){ this->source.ast_buffer.lock(); });

		while(this->reader.at_end() == false){
			const Result stmt_result = this->parse_stmt();

			switch(stmt_result.code()){
				case Result::Code::SUCCESS: {
					this->source.ast_buffer.getMutGlobalStmts().emplace_back(stmt_result.value());
				} break;

				case Result::Code::WRONG_TYPE: {
					this->context.emitError(
						"Unknown start to statement", Diagnostic::Location::get(this->reader.peek(), this->source)
					);
					return evo::resultError;
				} break;

				case Result::Code::ERROR: {
					return evo::resultError;
				} break;
			}
		}

		return evo::Result<>();
	}


	auto Parser::parse_stmt() -> Result {		
		const Token& peeked_token = this->reader[this->reader.peek()];

		if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
		
		switch(peeked_token.kind()){
			case Token::Kind::KEYWORD_VAR:         return this->parse_var_def<AST::VarDef::Kind::VAR>();
			case Token::Kind::KEYWORD_CONST:       return this->parse_var_def<AST::VarDef::Kind::CONST>();
			case Token::Kind::KEYWORD_DEF:         return this->parse_var_def<AST::VarDef::Kind::DEF>();
			case Token::Kind::KEYWORD_FUNC:        return this->parse_func_def<true>();
			case Token::Kind::KEYWORD_TYPE:        return this->parse_type_def();
			case Token::Kind::KEYWORD_IMPL:        return this->parse_interface_impl<true>();
			case Token::Kind::KEYWORD_RETURN:      return this->parse_return();
			case Token::Kind::KEYWORD_ERROR:       return this->parse_error();
			case Token::Kind::KEYWORD_UNREACHABLE: return this->parse_unreachable();
			case Token::Kind::KEYWORD_BREAK:       return this->parse_break();
			case Token::Kind::KEYWORD_CONTINUE:    return this->parse_continue();
			case Token::Kind::KEYWORD_DELETE:      return this->parse_delete();
			case Token::Kind::KEYWORD_IF:          return this->parse_conditional<false>();
			case Token::Kind::KEYWORD_WHEN:        return this->parse_conditional<true>();
			case Token::Kind::KEYWORD_WHILE:       return this->parse_while();
			case Token::Kind::KEYWORD_FOR:         return this->parse_for();
			case Token::Kind::KEYWORD_SWITCH:      return this->parse_switch<false>();
			case Token::Kind::KEYWORD_DEFER:       return this->parse_defer<false>();
			case Token::Kind::KEYWORD_ERROR_DEFER: return this->parse_defer<true>();
			case Token::Kind::KEYWORD_TRY:         return this->parse_try_stmt();
			case Token::Kind::KEYWORD_UNSAFE:      return this->parse_unsafe();
			case Token::Kind::KEYWORD_ASM:         return this->parse_asm<true>();
		}

		Result result = this->parse_assignment();
		if(result.code() != Result::Code::WRONG_TYPE){ return result; }

		result = this->parse_term_stmt();
		switch(result.code()){
			case Result::Code::SUCCESS: {
				switch(result.value().kind()){
					case AST::Kind::NEW:            case AST::Kind::INTERFACE_IMPL: case AST::Kind::INDEXER:
					case AST::Kind::TEMPLATED_EXPR: case AST::Kind::PREFIX:         case AST::Kind::POSTFIX:
					case AST::Kind::IDENT:          case AST::Kind::TYPE_THIS:      case AST::Kind::INTRINSIC:
					case AST::Kind::LITERAL:        case AST::Kind::THIS: {
						this->context.emitError(
							"Invalid statement", Diagnostic::Location::get(result.value(), this->source)
						);
						return Result::Code::ERROR;
					} break;

					default: {
						return result;
					} break;
				}
			} break;

			case Result::Code::WRONG_TYPE: {
				break;
			} break;

			case Result::Code::ERROR: {
				return Result::Code::ERROR;
			} break;
		}

		return this->parse_block(BlockLabelRequirement::NOT_ALLOWED);
	}


	template<AST::VarDef::Kind VAR_DEF_KIND>
	auto Parser::parse_var_def() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");

		if constexpr(VAR_DEF_KIND == AST::VarDef::Kind::VAR){
			if(this->assert_token(Token::Kind::KEYWORD_VAR).isError()){ return Result::Code::ERROR; }

		}else if constexpr(VAR_DEF_KIND == AST::VarDef::Kind::CONST){
			if(this->assert_token(Token::Kind::KEYWORD_CONST).isError()){ return Result::Code::ERROR; }
			
		}else{
			if(this->assert_token(Token::Kind::KEYWORD_DEF).isError()){ return Result::Code::ERROR; }
		}

		const Result ident = this->parse_ident();
		if(this->check_result(ident, "identifier in variable definition").isError()){ return Result::Code::ERROR; }

		if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
		auto type = std::optional<AST::Node>();
		if(this->reader[this->reader.peek()].kind() == Token::lookupKind(":")){
			if(this->assert_token(Token::lookupKind(":")).isError()){ return Result::Code::ERROR; }

			const Result type_result = this->parse_type<TypeKind::EXPLICIT_MAYBE_DEDUCER>();
			if(this->check_result(type_result, "type after [:] in variable definition").isError()){
				return Result::Code::ERROR;
			}

			type = type_result.value();
		}


		const Result attributes = this->parse_attribute_block();
		if(attributes.code() == Result::Code::ERROR){ return Result::Code::ERROR; }


		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		AST::VarDef::ValueKind value_kind = AST::VarDef::ValueKind::STRUCT_MEMBER;
		auto value = std::optional<AST::Node>();
		if(this->reader[this->reader.peek()].kind() == Token::lookupKind("=")){
			if(this->assert_token(Token::lookupKind("=")).isError()){ return Result::Code::ERROR; }

			if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }

			if(this->reader[this->reader.peek()].kind() == Token::Kind::KEYWORD_DELETE){
				this->reader.skip();
				value_kind = AST::VarDef::ValueKind::DELETE;

				if(this->reader[this->reader.peek()].kind() == Token::lookupKind("(")){
					this->reader.skip();
					
					const Result message = this->parse_expr();
					if(this->check_result(message, "message in deleted variable").isError()){
						return Result::Code::ERROR;
					}

					value = message.value();

					if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
					if(this->expect_token(Token::lookupKind(")"), "at end of deleted variable message").isError()){
						return Result::Code::ERROR;
					}
				}

			}else{
				const Result value_result = this->parse_expr();
				if(this->check_result(value_result, "expression after [=] in variable definition").isError()){
					return Result::Code::ERROR;
				}

				value_kind = AST::VarDef::ValueKind::VALUE;
				value = value_result.value();
			}
				
		}

		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		if(this->reader[this->reader.peek()].kind() == Token::lookupKind(";")){
			if(this->assert_token(Token::lookupKind(";")).isError()){ return Result::Code::ERROR; }

		}else if( // check for attributes in wrong place
			type.has_value() == false
			&& value.has_value() == false
			&& this->reader[this->reader.peek()].kind() == Token::lookupKind(":")
			&& this->source.getASTBuffer().getAttributeBlock(attributes.value()).attributes.empty() == false
		){
			this->context.emitError(
				"Attributes for variable definition in the wrong place",
				Diagnostic::Location::get(this->reader.peek(-1), this->source),
				evo::SmallVector<Diagnostic::Info>{
					Diagnostic::Info("If the variable is explicitly typed, the attributes go after the type")
				}
			);
			return Result::Code::ERROR;

		}else{
			this->expected_but_got("[;] at end of variable definition", this->reader.peek());
			return Result::Code::ERROR;
		}



		return this->source.ast_buffer.createVarDef(
			VAR_DEF_KIND, AST::ASTBuffer::getIdent(ident.value()), type, attributes.value(), value_kind, value
		);
	}


	template<bool MUST_HAVE_BODY>
	auto Parser::parse_func_def() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");
		if(this->assert_token(Token::Kind::KEYWORD_FUNC).isError()){ return Result::Code::ERROR; }

		const Token::ID name = this->reader.next();

		if(this->expect_num_left(4).isError()){ return Result::Code::ERROR; }

		switch(this->reader[name].kind()){
			case Token::Kind::IDENT:        case Token::Kind::ESCAPE_IDENT: case Token::Kind::KEYWORD_COPY:
			case Token::Kind::KEYWORD_MOVE: case Token::Kind::KEYWORD_NEW:  case Token::Kind::KEYWORD_DELETE:
			case Token::Kind::KEYWORD_AS:

			case Token::lookupKind("+"):    case Token::lookupKind("+%"):   case Token::lookupKind("+|"):
			case Token::lookupKind("-"):    case Token::lookupKind("-%"):   case Token::lookupKind("-|"):
			case Token::lookupKind("*"):    case Token::lookupKind("*%"):   case Token::lookupKind("*|"):
			case Token::lookupKind("/"):    case Token::lookupKind("%"):    case Token::lookupKind("=="):
			case Token::lookupKind("!="):   case Token::lookupKind("<"):    case Token::lookupKind("<="):
			case Token::lookupKind(">"):    case Token::lookupKind(">="):   case Token::lookupKind("!"):
			case Token::lookupKind("&&"):   case Token::lookupKind("||"):   case Token::lookupKind("<<"):
			case Token::lookupKind("<<|"):  case Token::lookupKind(">>"):   case Token::lookupKind("&"):
			case Token::lookupKind("|"):    case Token::lookupKind("^"):    case Token::lookupKind("~"):

			case Token::lookupKind("+="):   case Token::lookupKind("+%="):  case Token::lookupKind("+|="):
			case Token::lookupKind("-="):   case Token::lookupKind("-%="):  case Token::lookupKind("-|="):
			case Token::lookupKind("*="):   case Token::lookupKind("*%="):  case Token::lookupKind("*|="):
			case Token::lookupKind("/="):   case Token::lookupKind("%="):   case Token::lookupKind("<<="):
			case Token::lookupKind("<<|="): case Token::lookupKind(">>="):  case Token::lookupKind("&="):
			case Token::lookupKind("|="):   case Token::lookupKind("^="): {
				break;
			}

			case Token::lookupKind("["): {
				if(this->expect_token(Token::lookupKind("]"), "[]] at end of indexer overload name").isError()){
					return Result::Code::ERROR;
				}
			} break;

			default: {
				this->expected_but_got(
					"identifier or overloadable operator after [func] in function definition", this->reader.peek(-1)
				);
				return Result::Code::ERROR;
			}
		}


		if(this->reader[this->reader.peek()].kind() == Token::Kind::ATTRIBUTE){
			this->context.emitError(
				"Attributes for function definition in the wrong place",
				Diagnostic::Location::get(this->reader.peek(), this->source),
				evo::SmallVector<Diagnostic::Info>{
					Diagnostic::Info(
						"Attributes should be after the parentheses if function definition "
							"or after keyword [alias] if function alias definition"
					)
				}
			);
			return Result::Code::ERROR;
		}


		if(this->expect_token(Token::lookupKind("="), "after identifier in function definition").isError()){
			return Result::Code::ERROR;
		}


		if(this->reader[this->reader.peek()].kind() == Token::Kind::KEYWORD_DELETE){
			if(this->assert_token(Token::Kind::KEYWORD_DELETE).isError()){ return Result::Code::ERROR; }

			const Token::Kind member_token_kind = this->reader[name].kind();

			if(member_token_kind != Token::Kind::KEYWORD_COPY && member_token_kind != Token::Kind::KEYWORD_MOVE){
				if(member_token_kind == Token::Kind::IDENT || member_token_kind == Token::Kind::ESCAPE_IDENT){
					this->context.emitError(
						"Invalid deleted special method (not a special method)",
						Diagnostic::Location::get(name, this->source),
						evo::SmallVector<Diagnostic::Info>{Diagnostic::Info("Deleted overloads require parameters")}
					);
				}else{
					this->context.emitError(
						"Invalid deleted special method", Diagnostic::Location::get(name, this->source)
					);
				}
				return Result::Code::ERROR;
			}

			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			auto message = std::optional<AST::Node>();
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("(")){
				this->reader.skip();

				const Result message_res = this->parse_expr();
				if(this->check_result(message_res, "message in deleted special method").isError()){
					return Result::Code::ERROR;
				}

				message = message_res.value();

				if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }

				if(this->expect_token(Token::lookupKind(")"), "at end of deleted special method message").isError()){
					return Result::Code::ERROR;
				}
			}

			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			if(this->expect_token(Token::lookupKind(";"), "at end of deleted special method").isError()){
				return Result::Code::ERROR;
			}

			return this->source.ast_buffer.createDeletedSpecialMethod(name, message);

		}else if(this->reader[this->reader.peek()].kind() == Token::Kind::KEYWORD_ALIAS){
			this->reader.skip();

			const Result attributes = this->parse_attribute_block();
			if(attributes.code() == Result::Code::ERROR){ return Result::Code::ERROR; }

			if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }

			if(
				this->reader[name].kind() != Token::Kind::IDENT
				&& this->reader[name].kind() != Token::Kind::ESCAPE_IDENT
			){
				this->context.emitError(
					"Function alias cannot be an operator", Diagnostic::Location::get(name, this->source)
				);
				return Result::Code::ERROR;
			}

			const Result aliased_func = this->parse_expr();
			if(this->check_result(aliased_func, "aliased function").isError()){
				return Result::Code::ERROR;
			}

			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			if(this->expect_token(Token::lookupKind(";"), "at end of function alias").isError()){
				return Result::Code::ERROR;
			}

			return this->source.ast_buffer.createFuncAliasDef(name, attributes.value(), aliased_func.value());
		}


		auto template_pack_node = std::optional<AST::Node>();
		const Result template_pack_result = this->parse_template_pack();
		switch(template_pack_result.code()){
			case Result::Code::SUCCESS:   template_pack_node = template_pack_result.value(); break;
			case Result::Code::WRONG_TYPE: break;
			case Result::Code::ERROR:     return Result::Code::ERROR;	
		}

		evo::Result<FuncParams> params = this->parse_func_params();
		if(params.isError()){ return Result::Code::ERROR; }


		const Result attributes = this->parse_attribute_block();
		if(attributes.code() == Result::Code::ERROR){ return Result::Code::ERROR; }


		// deleting overload
		if(this->expect_num_left(3).isError()){ return Result::Code::ERROR; }
		if(this->reader[this->reader.peek()].kind() == Token::lookupKind("=")){
			this->reader.skip();

			const Token::ID delete_token_id = this->reader.next();
			if(this->reader[delete_token_id].kind() != Token::Kind::KEYWORD_DELETE){
				if(this->reader[delete_token_id].kind() == Token::Kind::KEYWORD_EXTERN){
					this->expected_but_got(
						"[delete] after `=` in function declaration",
						delete_token_id,
						evo::SmallVector<Diagnostic::Info>{
							Diagnostic::Info("Declaring a function as extern requires returns")
						}
					);

				}else{
					this->expected_but_got("[delete] after `=` in function declaration", delete_token_id);
				}

				return Result::Code::ERROR;
			}



			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }

			auto message = std::optional<AST::Node>();
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("(")){
				this->reader.skip();

				const Result message_res = this->parse_expr();
				if(this->check_result(message_res, "message in deleted function overload").isError()){
					return Result::Code::ERROR;
				}

				message = message_res.value();

				if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
				if(
					this->expect_token(
						Token::lookupKind(")"), "at end of deleted function overload message"
					).isError()
				){
					return Result::Code::ERROR;
				}
			}

			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			if(this->expect_token(Token::lookupKind(";"), "at end of deleted function overload").isError()){
				return Result::Code::ERROR;
			}

			return this->source.ast_buffer.createFuncDef(
				name,
				template_pack_node,
				std::move(params.value().params),
				params.value().is_variadic,
				AST::FuncDef::Kind::DELETE,
				attributes.value(),
				evo::SmallVector<AST::FuncDef::Return>(),
				evo::SmallVector<AST::FuncDef::Return>(),
				message
			);
		}




		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind("->"), "in function definition").isError()){
			return Result::Code::ERROR;
		}

		evo::Result<evo::SmallVector<AST::FuncDef::Return>> returns = this->parse_func_returns<!MUST_HAVE_BODY>();
		if(returns.isError()){ return Result::Code::ERROR; }

		evo::Result<evo::SmallVector<AST::FuncDef::Return>> error_returns = this->parse_func_error_returns();
		if(error_returns.isError()){ return Result::Code::ERROR; }


		// extern 
		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		if(this->reader[this->reader.peek()].kind() == Token::lookupKind("=")){
			this->reader.skip();

			const Token::ID extern_token_id = this->reader.next();
			if(this->reader[extern_token_id].kind() != Token::Kind::KEYWORD_EXTERN){
				if(this->reader[extern_token_id].kind() == Token::Kind::KEYWORD_DELETE){
					this->expected_but_got(
						"[extern] after `=` in function declaration",
						extern_token_id,
						evo::SmallVector<Diagnostic::Info>{
							Diagnostic::Info("Deleted functions do not have returns")
						}
					);

				}else{
					this->expected_but_got("[extern] after `=` in function declaration", extern_token_id);
				}

				return Result::Code::ERROR;
			}


			if(this->expect_num_left(3).isError()){ return Result::Code::ERROR; }
			if(this->expect_token(Token::lookupKind("("), "after [extern]").isError()){
				return Result::Code::ERROR;
			}

			const Result language_res = this->parse_expr();
			if(this->check_result(language_res, "language in extern function declaration").isError()){
				return Result::Code::ERROR;
			}

			if(
				this->expect_token(
					Token::lookupKind(")"), "after extern function declaration language argument"
				).isError()
			){
				return Result::Code::ERROR;
			}

			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			if(this->expect_token(Token::lookupKind(";"), "at end of extern function declaration").isError()){
				return Result::Code::ERROR;
			}

			return this->source.ast_buffer.createFuncDef(
				name,
				template_pack_node,
				std::move(params.value().params),
				params.value().is_variadic,
				AST::FuncDef::Kind::EXTERN,
				attributes.value(),
				std::move(returns.value()),
				std::move(error_returns.value()),
				language_res.value()
			);
		}


		const Result block = this->parse_block(BlockLabelRequirement::NOT_ALLOWED);

		if constexpr(MUST_HAVE_BODY){
			if(this->check_result(block, "statement block in function definition").isError()){
				return Result::Code::ERROR;
			}

			return this->source.ast_buffer.createFuncDef(
				name,
				template_pack_node,
				std::move(params.value().params),
				params.value().is_variadic,
				AST::FuncDef::Kind::DEF,
				attributes.value(),
				std::move(returns.value()),
				std::move(error_returns.value()),
				block.value()
			);

		}else{
			switch(block.code()){
				case Result::Code::SUCCESS: {
					return this->source.ast_buffer.createFuncDef(
						name,
						template_pack_node,
						std::move(params.value().params),
						params.value().is_variadic,
						AST::FuncDef::Kind::DEF,
						attributes.value(),
						std::move(returns.value()),
						std::move(error_returns.value()),
						block.value()
					);
				} break;

				case Result::Code::WRONG_TYPE: {
					if(this->expect_token(
						Token::lookupKind(";"), "or function block at end of function definition"
					).isError()){
						return Result::Code::ERROR;
					}

					return this->source.ast_buffer.createFuncDef(
						name,
						template_pack_node,
						std::move(params.value().params),
						params.value().is_variadic,
						AST::FuncDef::Kind::DEF,
						attributes.value(),
						std::move(returns.value()),
						std::move(error_returns.value()),
						std::nullopt
					);
				} break;

				case Result::Code::ERROR: {
					return Result::Code::ERROR;
				} break;
			}

			evo::unreachable();
		}

	}


	auto Parser::parse_type_def() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");
		if(this->assert_token(Token::Kind::KEYWORD_TYPE).isError()){ return Result::Code::ERROR; }

		const Result ident = this->parse_ident();
		if(this->check_result(ident, "identifier in type definition").isError()){ return Result::Code::ERROR; }

		if(this->expect_num_left(4).isError()){ return Result::Code::ERROR; }

		if(this->reader[this->reader.peek()].kind() == Token::Kind::ATTRIBUTE){
			this->context.emitError(
				"Attributes for type definition in the wrong place",
				Diagnostic::Location::get(this->reader.peek(), this->source),
				evo::SmallVector<Diagnostic::Info>{
					Diagnostic::Info(
						"Attributes should be after the type kind keyword ([struct], [union], [enum], or [alias])"
					)
				}
			);
			return Result::Code::ERROR;
		}


		if(this->expect_token(Token::lookupKind("="), "in type definition").isError()){ return Result::Code::ERROR; }

		switch(this->reader[this->reader.peek()].kind()){
			case Token::Kind::KEYWORD_STRUCT:    return this->parse_struct_def(ident.value());
			case Token::Kind::KEYWORD_UNION:     return this->parse_union_def(ident.value());
			case Token::Kind::KEYWORD_ENUM:      return this->parse_enum_def(ident.value());
			case Token::Kind::KEYWORD_ALIAS:     return this->parse_type_alias(ident.value());
			case Token::Kind::KEYWORD_INTERFACE: return this->parse_interface_def(ident.value());
			case Token::Kind::KEYWORD_DELETE:    return this->parse_deleted_type_def(ident.value());
		}

		this->expected_but_got("valid type kind ([struct], [union], [enum], or [alias])", this->reader.peek());
		return Result::Code::ERROR;
	}


	auto Parser::parse_struct_def(const AST::Node& ident) -> Result {
		if(this->assert_token(Token::Kind::KEYWORD_STRUCT).isError()){ return Result::Code::ERROR; }

		auto template_pack_node = std::optional<AST::Node>();
		const Result template_pack_result = this->parse_template_pack();
		switch(template_pack_result.code()){
			case Result::Code::SUCCESS:    template_pack_node = template_pack_result.value(); break;
			case Result::Code::WRONG_TYPE: break;
			case Result::Code::ERROR:      return Result::Code::ERROR;	
		}

		const Result attributes = this->parse_attribute_block();
		if(attributes.code() == Result::Code::ERROR){ return Result::Code::ERROR; }

		const Result block = this->parse_block(BlockLabelRequirement::NOT_ALLOWED);
		if(this->check_result(block, "statement block in struct definition").isError()){// TODO(FUTURE): better message
			return Result::Code::ERROR;
		}

		return this->source.ast_buffer.createStructDef(
			AST::ASTBuffer::getIdent(ident), template_pack_node, std::move(attributes.value()), block.value()
		);
	}


	auto Parser::parse_union_def(const AST::Node& ident) -> Result {
		if(this->assert_token(Token::Kind::KEYWORD_UNION).isError()){ return Result::Code::ERROR; }

		const Result attributes = this->parse_attribute_block();
		if(attributes.code() == Result::Code::ERROR){ return Result::Code::ERROR; }

		if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind("{"), "to begin union block").isError()){ return Result::Code::ERROR; }

		auto fields = evo::SmallVector<AST::UnionDef::Field>();
		auto statements = evo::SmallVector<AST::Node>();

		while(true){
			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("}")){
				this->reader.skip();
				break;
			}


			const Result field_ident = this->parse_ident();
			// TODO(PERF): remove? parse_ident can't error
			if(field_ident.code() == Result::Code::ERROR){ return Result::Code::ERROR; } 


			if(field_ident.code() == Result::Code::SUCCESS){ // is field
				if(this->expect_num_left(3).isError()){ return Result::Code::ERROR; }
				if(this->expect_token(Token::lookupKind(":"), "after identifier in union field").isError()){
					return Result::Code::ERROR;
				}

				const Result type = this->parse_type<TypeKind::EXPLICIT>();
				if(this->check_result(type, "type after [:] in union definition").isError()){
					return Result::Code::ERROR;
				}

				if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
				if(this->expect_token(Token::lookupKind(","), "after type in union field").isError()){
					return Result::Code::ERROR;
				}

				fields.emplace_back(AST::ASTBuffer::getIdent(field_ident.value()), type.value());
				
			}else{ // is statement
				const Result stmt = this->parse_stmt();
				if(this->check_result(
					stmt, "field or statement in union definition, or [}] at end of union definition block"
				).isError()){
					return Result::Code::ERROR;
				}

				statements.emplace_back(stmt.value());
			}
		}


		if(fields.empty()){
			this->context.emitError(
				"Enum must be defined with at least one field",
				Diagnostic::Location::get(AST::ASTBuffer::getIdent(ident), this->source)
			);
			return Result::Code::ERROR;
		}


		return this->source.ast_buffer.createUnionDef(
			AST::ASTBuffer::getIdent(ident), attributes.value(), std::move(fields), std::move(statements)
		);
	}


	auto Parser::parse_enum_def(const AST::Node& ident) -> Result {
		if(this->assert_token(Token::Kind::KEYWORD_ENUM).isError()){ return Result::Code::ERROR; }

		auto underlying_type = std::optional<AST::Node>();
		if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
		if(this->reader[this->reader.peek()].kind() == Token::lookupKind("(")){
			if(this->assert_token(Token::lookupKind("(")).isError()){ return Result::Code::ERROR; }

			const Result underlying_type_result = this->parse_type<TypeKind::EXPLICIT>();
			if(this->check_result(underlying_type_result, "enum underlying type").isError()){
				return Result::Code::ERROR;
			}

			underlying_type = underlying_type_result.value();

			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			if(this->expect_token(Token::lookupKind(")"), "after enum underlying type").isError()){
				return Result::Code::ERROR;
			}
		}

		const Result attributes = this->parse_attribute_block();
		if(attributes.code() == Result::Code::ERROR){ return Result::Code::ERROR; }

		if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind("{"), "to begin enum block").isError()){ return Result::Code::ERROR; }

		auto enumerators = evo::SmallVector<AST::EnumDef::Enumerator>();
		auto statements = evo::SmallVector<AST::Node>();

		while(true){
			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("}")){
				this->reader.skip();
				break;
			}


			const Result enumerator_ident = this->parse_ident();
			// TODO(PERF): remove? parse_ident can't error
			if(enumerator_ident.code() == Result::Code::ERROR){ return Result::Code::ERROR; } 


			if(enumerator_ident.code() == Result::Code::SUCCESS){ // is field
				auto enumerator_value = std::optional<AST::Node>();

				if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
				if(this->reader[this->reader.peek()].kind() == Token::lookupKind("=")){
					this->reader.skip();

					const Result enumerator_value_result = this->parse_expr();
					if(this->check_result(enumerator_value_result, "enumerator value").isError()){
						return Result::Code::ERROR;
					}

					enumerator_value = enumerator_value_result.value();
				}

				if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
				if(this->expect_token(Token::lookupKind(","), "after type in enum enumerator").isError()){
					return Result::Code::ERROR;
				}

				enumerators.emplace_back(AST::ASTBuffer::getIdent(enumerator_ident.value()), enumerator_value);

			}else{ // is statement
				const Result stmt = this->parse_stmt();
				if(this->check_result(
					stmt, "field or statement in enum definition, or [}] at end of enum definition block"
				).isError()){
					return Result::Code::ERROR;
				}

				statements.emplace_back(stmt.value());
			}
		}


		if(enumerators.empty()){
			this->context.emitError(
				"Enum must be defined with at least one enumerator",
				Diagnostic::Location::get(AST::ASTBuffer::getIdent(ident), this->source)
			);
			return Result::Code::ERROR;
		}


		return this->source.ast_buffer.createEnumDef(
			AST::ASTBuffer::getIdent(ident),
			underlying_type,
			attributes.value(),
			std::move(enumerators),
			std::move(statements)
		);
	}


	auto Parser::parse_type_alias(const AST::Node& ident) -> Result {
		if(this->assert_token(Token::Kind::KEYWORD_ALIAS).isError()){ return Result::Code::ERROR; }

		const Result template_pack_result = this->parse_template_pack();
		auto template_pack = std::optional<AST::Node>();
		switch(template_pack_result.code()){
			case Result::Code::SUCCESS: {
				template_pack = template_pack_result.value();
			} break;

			case Result::Code::WRONG_TYPE: break;
			case Result::Code::ERROR: return Result::Code::ERROR;
		}


		const Result attributes = this->parse_attribute_block();
		if(attributes.code() == Result::Code::ERROR){ return Result::Code::ERROR; }

		const Result type = this->parse_type<TypeKind::EXPLICIT>();
		if(this->check_result(type, "type in type alias definition").isError()){ return Result::Code::ERROR; } 

		if(this->expect_token(Token::lookupKind(";"), "at end of type alias definition").isError()){
			return Result::Code::ERROR;
		}

		return this->source.ast_buffer.createAliasDef(
			AST::ASTBuffer::getIdent(ident), template_pack, attributes.value(), type.value()
		);
	}



	auto Parser::parse_interface_def(const AST::Node& ident) -> Result {
		if(this->assert_token(Token::Kind::KEYWORD_INTERFACE).isError()){ return Result::Code::ERROR; }

		const Result attributes = this->parse_attribute_block();
		if(attributes.code() == Result::Code::ERROR){ return Result::Code::ERROR; }

		if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind("{"), "after [=] in interface definition").isError()){
			return Result::Code::ERROR;
		}


		auto methods = evo::SmallVector<AST::Node>();
		auto impls = evo::SmallVector<AST::Node>();

		while(this->reader[this->reader.peek()].kind() != Token::lookupKind("}")){
			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }

			switch(this->reader[this->reader.peek()].kind()){
				case Token::Kind::KEYWORD_FUNC: {
					const Result method = this->parse_func_def<false>();
					if(this->check_result(
						method,
						"interface method definition, impl, when, interface member, or end of interface definition"
					).isError()){
						return Result::Code::ERROR;
					}

					methods.emplace_back(method.value());
				} break;

				case Token::Kind::KEYWORD_IMPL: {
					const Result impl_res = this->parse_interface_impl<false>();

					if(this->check_result(
						impl_res,
						"interface method definition, impl, when, interface member, or end of interface definition"
					).isError()){
						return Result::Code::ERROR;
					}

					impls.emplace_back(impl_res.value());
				} break;

				case Token::Kind::KEYWORD_WHEN: {
					const Result when_res = this->parse_conditional<true>();

					if(this->check_result(
						when_res,
						"interface method definition, impl, when, interface member, or end of interface definition"
					).isError()){
						return Result::Code::ERROR;
					}

					impls.emplace_back(when_res.value());
				} break;

				case Token::Kind::KEYWORD_INTERFACE: {
					const Result interface_member = this->parse_interface_member();

					if(this->check_result(
						interface_member,
						"interface method definition, impl, when, interface member, or end of interface definition"
					).isError()){
						return Result::Code::ERROR;
					}

					methods.emplace_back(interface_member.value());
				} break;

				default: {
					this->expected_but_got(
						"interface method definition, impl, when, interface member, or end of interface definition",
						this->reader.peek()
					);
					return Result::Code::ERROR;
				} break;
			}
		}

		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind("}"), "at end of interface definition").isError()){
			return Result::Code::ERROR;
		}

		return this->source.ast_buffer.createInterfaceDef(
			AST::ASTBuffer::getIdent(ident), attributes.value(), std::move(methods), std::move(impls)
		);
	}


	auto Parser::parse_deleted_type_def(const AST::Node& ident) -> Result {
		if(this->assert_token(Token::Kind::KEYWORD_DELETE).isError()){ return Result::Code::ERROR; }

		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }

		auto message = std::optional<AST::Node>();
		if(this->reader[this->reader.peek()].kind() == Token::lookupKind("(")){
			this->reader.skip();

			const Result expr = this->parse_expr();
			if(this->check_result(expr, "message after [(] in deleted type statement").isError()){
				return Result::Code::ERROR;
			}

			message = expr.value();

			if(this->expect_token(Token::lookupKind(")"), "at end of deleted type statement message").isError()){
				return Result::Code::ERROR;
			}
		}

		if(this->expect_token(Token::lookupKind(";"), "at end of deleted type statement message").isError()){
			return Result::Code::ERROR;
		}

		return this->source.ast_buffer.createDeletedTypeDef(AST::ASTBuffer::getIdent(ident), message);
	}


	template<bool ALLOW_METHOD_IDENTS>
	auto Parser::parse_interface_impl() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");
		if(this->assert_token(Token::Kind::KEYWORD_IMPL).isError()){ return Result::Code::ERROR; }

		const Result target = this->parse_type<TypeKind::EXPLICIT_MAYBE_ANONYMOUS_DEDUCER>();
		if(this->check_result(target, "interface impl target").isError()){ return Result::Code::ERROR; }

		const Result impl_attributes = this->parse_attribute_block();
		if(impl_attributes.code() == Result::Code::ERROR){ return Result::Code::ERROR; }

		if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind("{"), "after target interface in interface impl").isError()){
			return Result::Code::ERROR;
		}


		auto methods = evo::SmallVector<AST::InterfaceImpl::Method>();

		while(true){
			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("}")){
				if(this->assert_token(Token::lookupKind("}")).isError()){ return Result::Code::ERROR; }
				break;
			}

			const Result method_ident = this->parse_ident();
			if(this->check_result(method_ident, "method identifier in interface impl").isError()){
				return Result::Code::ERROR;
			}

			if(this->expect_num_left(3).isError()){ return Result::Code::ERROR; }
			if(this->expect_token(Token::lookupKind("="), "after method identifier in interface impl").isError()){
				return Result::Code::ERROR;
			}


			switch(this->reader[this->reader.peek()].kind()){
				case Token::Kind::IDENT: case Token::Kind::ESCAPE_IDENT: {
					if constexpr(ALLOW_METHOD_IDENTS){
						methods.emplace_back(AST::ASTBuffer::getIdent(method_ident.value()), this->reader.next());
					}else{
						this->expected_but_got(
							"method value in interface impl",
							this->reader.peek(),
							evo::SmallVector<Diagnostic::Info>{
								Diagnostic::Info(
									"Method identitiers are only allowed if the impl is defined within the target type"
								)
							}
						);
						return Result::Code::ERROR;
					}
				} break;

				case Token::lookupKind("("): {
					evo::Result<FuncParams> params = this->parse_func_params();
					if(params.isError()){ return Result::Code::ERROR; }


					const Result attribute_block = this->parse_attribute_block();
					if(attribute_block.code() == Result::Code::ERROR){ return Result::Code::ERROR; }

					if(this->expect_num_left(3).isError()){ return Result::Code::ERROR; }
					if(this->expect_token(Token::lookupKind("->"), "in function definition").isError()){
						return Result::Code::ERROR;
					}

					evo::Result<evo::SmallVector<AST::FuncDef::Return>> returns = this->parse_func_returns<false>();
					if(returns.isError()){ return Result::Code::ERROR; }

					evo::Result<evo::SmallVector<AST::FuncDef::Return>> error_returns =
						this->parse_func_error_returns();
					if(error_returns.isError()){ return Result::Code::ERROR; }

					const Result block = this->parse_block(BlockLabelRequirement::NOT_ALLOWED);
					if(this->check_result(block, "block in interface impl").isError()){ return Result::Code::ERROR; }

					const AST::Node created_func_def_node = this->source.ast_buffer.createFuncDef(
						AST::ASTBuffer::getIdent(method_ident.value()),
						std::nullopt,
						std::move(params.value().params),
						params.value().is_variadic,
						AST::FuncDef::Kind::DEF,
						attribute_block.value(),
						std::move(returns.value()),
						std::move(error_returns.value()),
						block.value()
					);

					methods.emplace_back(AST::ASTBuffer::getIdent(method_ident.value()), created_func_def_node);
				} break;

				case Token::Kind::KEYWORD_IMPL: {
					const Result member_impl = this->parse_interface_impl<ALLOW_METHOD_IDENTS>();
					if(member_impl.code() == Result::Code::ERROR){ return Result::Code::ERROR; }

					methods.emplace_back(AST::ASTBuffer::getIdent(method_ident.value()), member_impl.value());
				} break;

				default: {
					this->expected_but_got("method value in interface impl", this->reader.peek());
					return Result::Code::ERROR;
				} break;
			}


			// check if ending or should continue
			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			const Token::Kind after_arg_next_token_kind = this->reader[this->reader.next()].kind();
			if(after_arg_next_token_kind != Token::lookupKind(",")){
				if(after_arg_next_token_kind != Token::lookupKind("}")){
					this->expected_but_got(
						"[,] at end of interface impl method or [}] at end of interface impl",
						this->reader.peek(-1)
					);
					return Result::Code::ERROR;
				}

				break;
			}
		}

		return this->source.ast_buffer.createInterfaceImpl(target.value(), impl_attributes.value(), std::move(methods));
	}


	auto Parser::parse_interface_member() -> Result {
		if(this->assert_token(Token::Kind::KEYWORD_INTERFACE).isError()){ return Result::Code::ERROR; }

		if(this->expect_num_left(4).isError()){ return Result::Code::ERROR; }

		const Result ident = this->parse_ident();
		if(this->check_result(ident, "identifier in interface member").isError()){ return Result::Code::ERROR; }

		if(this->expect_token(Token::lookupKind("="), "after identifier in interface member").isError()){
			return Result::Code::ERROR;
		}

		const Result interface = this->parse_type<TypeKind::EXPLICIT>();
		if(this->check_result(ident, "interface in interface member").isError()){ return Result::Code::ERROR; }

		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }		
		if(this->expect_token(Token::lookupKind(";"), "after identifier in interface member").isError()){
			return Result::Code::ERROR;
		}


		return this->source.ast_buffer.createInterfaceMember(
			AST::ASTBuffer::getIdent(ident.value()), interface.value()
		);
	}




	auto Parser::parse_return() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");
		const Token::ID start_location = this->reader.peek();
		if(this->assert_token(Token::Kind::KEYWORD_RETURN).isError()){ return Result::Code::ERROR; }

		auto label = std::optional<AST::Node>();
		auto expr = evo::Variant<std::monostate, AST::Node, Token::ID>();

		if(this->reader[this->reader.peek()].kind() == Token::lookupKind("->")){
			if(this->assert_token(Token::lookupKind("->")).isError()){ return Result::Code::ERROR; }

			const Result label_result = this->parse_ident();
			if(this->check_result(label_result, "identifier in return block label").isError()){
				return Result::Code::ERROR;
			}
			label = label_result.value();
		}

		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		if(this->reader[this->reader.peek()].kind() == Token::lookupKind("...")){
			expr = this->reader.next();
		}else{
			const Result expr_result = this->parse_expr();
			if(expr_result.code() == Result::Code::ERROR){
				return Result::Code::ERROR;
			}else if(expr_result.code() == Result::Code::SUCCESS){
				expr = expr_result.value();
			}
		}

		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind(";"), "at the end of a [return] statement").isError()){
			return Result::Code::ERROR;
		}

		return this->source.ast_buffer.createReturn(start_location, label, expr);
	}


	auto Parser::parse_error() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");
		const Token::ID start_location = this->reader.peek();
		if(this->assert_token(Token::Kind::KEYWORD_ERROR).isError()){ return Result::Code::ERROR; }

		auto expr = evo::Variant<std::monostate, AST::Node, Token::ID>();

		if(this->reader[this->reader.peek()].kind() == Token::lookupKind("...")){
			expr = this->reader.next();
		}else{
			const Result expr_result = this->parse_expr();
			if(expr_result.code() == Result::Code::ERROR){
				return Result::Code::ERROR;
			}else if(expr_result.code() == Result::Code::SUCCESS){
				expr = expr_result.value();
			}
		}


		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind(";"), "at the end of a [error] statement").isError()){
			return Result::Code::ERROR;
		}

		return this->source.ast_buffer.createError(start_location, expr);
	}


	auto Parser::parse_unreachable() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");
		const Token::ID keyword = this->reader.peek();
		if(this->assert_token(Token::Kind::KEYWORD_UNREACHABLE).isError()){ return Result::Code::ERROR; }


		auto message = std::optional<AST::Node>();
		if(this->reader[this->reader.peek()].kind() == Token::lookupKind("(")){
			this->reader.skip();

			const Result expr_result = this->parse_expr();
			if(this->check_result(expr_result, "message after [(] in unreachable statement").isError()){
				return Result::Code::ERROR;
			}


			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			if(this->expect_token(Token::lookupKind(")"), "at end of unreachable statement").isError()){
				return Result::Code::ERROR;
			}

			message = expr_result.value();

			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		}

		if(this->expect_token(Token::lookupKind(";"), "at the end of a unreachable statement").isError()){
			return Result::Code::ERROR;
		}

		return this->source.ast_buffer.createUnreachable(keyword, message);
	}



	auto Parser::parse_break() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");
		const Token::ID keyword_token_id = this->reader.peek();
		if(this->assert_token(Token::Kind::KEYWORD_BREAK).isError()){ return Result::Code::ERROR; }


		auto label = std::optional<Token::ID>();
		if(this->reader[this->reader.peek()].kind() == Token::lookupKind("->")){
			if(this->assert_token(Token::lookupKind("->")).isError()){ return Result::Code::ERROR; }

			const Result label_result = this->parse_ident();
			if(this->check_result(label_result, "label after [->] in break statement").isError()){
				return Result::Code::ERROR;
			}

			label = AST::ASTBuffer::getIdent(label_result.value());

			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		}

		if(this->expect_token(Token::lookupKind(";"), "at the end of a [break] statement").isError()){
			return Result::Code::ERROR;
		}

		return this->source.ast_buffer.createBreak(keyword_token_id, label);
	}


	auto Parser::parse_continue() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");
		const Token::ID keyword_token_id = this->reader.peek();
		if(this->assert_token(Token::Kind::KEYWORD_CONTINUE).isError()){ return Result::Code::ERROR; }


		auto label = std::optional<Token::ID>();
		if(this->reader[this->reader.peek()].kind() == Token::lookupKind("->")){
			if(this->assert_token(Token::lookupKind("->")).isError()){ return Result::Code::ERROR; }

			const Result label_result = this->parse_ident();
			if(this->check_result(label_result, "label after [->] in break statement").isError()){
				return Result::Code::ERROR;
			}

			label = AST::ASTBuffer::getIdent(label_result.value());

			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		}

		if(this->expect_token(Token::lookupKind(";"), "at the end of a [break] statement").isError()){
			return Result::Code::ERROR;
		}

		return this->source.ast_buffer.createContinue(keyword_token_id, label);
	}



	auto Parser::parse_delete() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");
		const Token::ID keyword_token_id = this->reader.peek();
		if(this->assert_token(Token::Kind::KEYWORD_DELETE).isError()){ return Result::Code::ERROR; }

		const Result expr = this->parse_expr();
		if(this->check_result(expr, "expression in [delete] statement").isError()){
			return Result::Code::ERROR;
		}

		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind(";"), "at the end of a [delete] statement").isError()){
			return Result::Code::ERROR;
		}

		return this->source.ast_buffer.createDelete(keyword_token_id, expr.value());
	}



	template<bool IS_WHEN>
	auto Parser::parse_conditional() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");
		const Token::ID keyword_token_id = this->reader.peek();


		static constexpr Token::Kind COND_TOKEN_KIND = IS_WHEN ? Token::Kind::KEYWORD_WHEN : Token::Kind::KEYWORD_IF;
		if(this->assert_token(COND_TOKEN_KIND).isError()){ return Result::Code::ERROR; }

		if constexpr(IS_WHEN){
			if(this->reader[this->reader.peek()].kind() == Token::Kind::KEYWORD_SWITCH){
				if(this->expect_num_left(6).isError()){ return Result::Code::ERROR; }
				return this->parse_switch<true>();
			}
		}


		if(this->expect_token(Token::lookupKind("("), "in conditional statement").isError()){
			return Result::Code::ERROR;
		}

		const Result cond = this->parse_expr();

		if(this->expect_num_left(3).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind(")"), "in conditional statement").isError()){
			return Result::Code::ERROR;
		}


		auto unwrap_ident = std::optional<Token::ID>();
		if(this->reader[this->reader.peek()].kind() == Token::lookupKind("[")){
			this->reader.skip();

			if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
			
			const Result unwrap_ident_result = this->parse_ident();
			if(this->check_result(unwrap_ident_result, "identifier in conditional optional unwrap").isError()){
				return Result::Code::ERROR;
			}

			if(this->expect_token(Token::lookupKind("]"), "after conditional optional unwrap identifier").isError()){
				return Result::Code::ERROR;
			}

			unwrap_ident = AST::ASTBuffer::getIdent(unwrap_ident_result.value());
		}




		auto attributes = std::optional<AST::Node>();
		if constexpr(IS_WHEN){
			const Result attributes_res = this->parse_attribute_block();
			if(attributes_res.code() == Result::Code::ERROR){ return Result::Code::ERROR; }
			attributes = attributes_res.value();
		}


		const Result then_block = this->parse_block(BlockLabelRequirement::NOT_ALLOWED);
		if(this->check_result(then_block, "statement block in conditional statement").isError()){
			return Result::Code::ERROR;
		}

		auto else_token = std::optional<Token::ID>();
		auto else_block = std::optional<AST::Node>();
		if(this->reader.at_end() == false && this->reader[this->reader.peek()].kind() == Token::Kind::KEYWORD_ELSE){
			else_token = this->reader.next();

			if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }

			const Token::Kind else_if_kind = this->reader[this->reader.peek()].kind();

			if(else_if_kind == Token::lookupKind("{")){
				const Result else_block_result = this->parse_block(BlockLabelRequirement::NOT_ALLOWED);
				if(this->check_result(else_block_result, "statement block in conditional statement").isError()){
					return Result::Code::ERROR;
				}

				else_block = else_block_result.value();

			}else if(else_if_kind != COND_TOKEN_KIND){
				if constexpr(IS_WHEN){
					if(else_if_kind == Token::Kind::KEYWORD_IF){
						this->expected_but_got(
							"[when] after [else]",
							this->reader.peek(),
							evo::SmallVector<Diagnostic::Info>{
								Diagnostic::Info("Cannot mix [if] and [when] in a chain"),
							}
						);
					}else{
						this->expected_but_got("[when] or [{] after [else]", this->reader.peek());
					}
				}else{
					if(else_if_kind == Token::Kind::KEYWORD_WHEN){
						this->expected_but_got(
							"[if] after [else]",
							this->reader.peek(),
							evo::SmallVector<Diagnostic::Info>{
								Diagnostic::Info("Cannot mix [if] and [when] in a chain"),
							}
						);
					}else{
						this->expected_but_got("[if] or [{] after [else]", this->reader.peek());
					}
				}
				return Result::Code::ERROR;

			}else{
				if constexpr(IS_WHEN){
					if(this->reader[this->reader.peek(1)].kind() == Token::Kind::KEYWORD_SWITCH){
						this->context.emitError(
							"Cannot mix [when] and [when] [switch] in a chain",
							Diagnostic::Location::get(this->reader.peek(1), this->source)
						);
						return Result::Code::ERROR;
					}
				}

				const Result else_block_result = this->parse_conditional<IS_WHEN>();
				if(this->check_result(else_block_result, "statement block in conditional statement").isError()){
					return Result::Code::ERROR;
				}

				else_block = else_block_result.value();
			}
		}

		const Token::ID close_brace_token = this->reader.peek(-1);


		if constexpr(IS_WHEN){
			if(unwrap_ident.has_value()){
				this->context.emitError(
					"optional unwrap when conditional is currenlty unimplemented",
					Diagnostic::Location::get(keyword_token_id, this->source)
				);
				return Result::Code::ERROR;
			}

			return this->source.ast_buffer.createWhenConditional(
				keyword_token_id, cond.value(), *attributes, then_block.value(), else_block
			);
		}else{
			return this->source.ast_buffer.createConditional(
				keyword_token_id,
				else_token,
				close_brace_token,
				cond.value(),
				unwrap_ident,
				then_block.value(),
				else_block
			);
		}
	}


	auto Parser::parse_while() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");
		const Token::ID start_location = this->reader.peek();
		if(this->assert_token(Token::Kind::KEYWORD_WHILE).isError()){ return Result::Code::ERROR; }

		if(this->expect_token(Token::lookupKind("("), "in while loop").isError()){ return Result::Code::ERROR; }

		const Result cond = this->parse_expr();
		if(this->check_result(cond, "condition in while loop").isError()){ return Result::Code::ERROR; }

		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind(")"), "in while loop").isError()){ return Result::Code::ERROR; }

		const Result block = this->parse_block(BlockLabelRequirement::OPTIONAL);
		if(this->check_result(block, "statement block in while loop").isError()){ return Result::Code::ERROR; }

		return this->source.ast_buffer.createWhile(start_location, cond.value(), block.value());
	}


	auto Parser::parse_for() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");
		const Token::ID keyword = this->reader.peek();
		if(this->assert_token(Token::Kind::KEYWORD_FOR).isError()){ return Result::Code::ERROR; }


		//////////////////
		// iterables

		auto iterables = evo::SmallVector<AST::Node>();

		if(this->expect_token(Token::lookupKind("("), "at beginning of for loop iterables block").isError()){
			return Result::Code::ERROR;
		}

		while(true){
			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind(")")){
				if(this->assert_token(Token::lookupKind(")")).isError()){ return Result::Code::ERROR; }
				break;
			}

			const Result expr_result = this->parse_expr();
			if(this->check_result(expr_result, "iterable expression in for loop iterables block").isError()){
				return Result::Code::ERROR;
			}

			iterables.emplace_back(expr_result.value());

			// check if ending or should continue
			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			const Token::Kind after_arg_next_token_kind = this->reader[this->reader.next()].kind();
			if(after_arg_next_token_kind != Token::lookupKind(",")){
				if(after_arg_next_token_kind != Token::lookupKind(")")){
					this->expected_but_got(
						"[,] at end of iterable expression or [)] at end of for loop iterables block",
						this->reader.peek(-1)
					);
					return Result::Code::ERROR;
				}

				break;
			}
		}

		if(iterables.empty()){
			this->context.emitError(
				"For loop must have at least 1 iterable expression",
				Diagnostic::Location::get(this->reader.peek(-1), this->source)
			);
			return Result::Code::ERROR;
		}


		//////////////////
		// parameters

		if(this->expect_num_left(7).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind("["), "at beginning of for loop parameters block").isError()){
			return Result::Code::ERROR;
		}

		auto values = evo::SmallVector<AST::For::Param>();
		values.reserve(iterables.size());
		while(true){
			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("]")){
				if(this->assert_token(Token::lookupKind("]")).isError()){ return Result::Code::ERROR; }
				break;
			}


			const Result param_ident = this->parse_ident();
			if(this->check_result(param_ident, "identifier in for loop value parameter").isError()){
				return Result::Code::ERROR;
			}

			if(this->expect_num_left(3).isError()){ return Result::Code::ERROR; }
			if(this->expect_token(Token::lookupKind(":"), "after for loop value parameter identifier").isError()){
				return Result::Code::ERROR;
			}

			const Result param_type = this->parse_type<TypeKind::EXPLICIT_MAYBE_DEDUCER>();
			if(this->check_result(param_type, "type after [:] in for loop value parameter definition").isError()){
				return Result::Code::ERROR;
			}


			bool is_mut = false;

			if(this->expect_num_left(3).isError()){ return Result::Code::ERROR; }
			switch(this->reader[this->reader.peek()].kind()){
				case Token::Kind::KEYWORD_READ: {
					this->reader.skip();
				} break;

				case Token::Kind::KEYWORD_MUT: {
					this->reader.skip();
					is_mut = true;
				} break;

				case Token::Kind::KEYWORD_IN: {
					this->context.emitError(
						"For value parameters cannot have the kind [in]",
						Diagnostic::Location::get(this->reader.peek(), this->source)
					);
					return Result::Code::ERROR;
				} break;

				default: {
					// do nothing...
				} break;
			}


			values.emplace_back(AST::ASTBuffer::getIdent(param_ident.value()), param_type.value(), is_mut);


			// check if ending or should continue
			const Token::Kind after_arg_next_token_kind = this->reader[this->reader.next()].kind();
			if(after_arg_next_token_kind != Token::lookupKind(",")){
				if(after_arg_next_token_kind != Token::lookupKind("]")){
					this->expected_but_got(
						"[,] at end of for loop parameter or []] at end of for loop parameter block",
						this->reader.peek(-1)
					);
					return Result::Code::ERROR;
				}

				break;
			}
		}


		//////////////////
		// checking of iterables / values

		if(iterables.size() != values.size()){
			const Diagnostic::Location location = [&]() -> Diagnostic::Location {
				if(iterables.size() < values.size()){
					return Diagnostic::Location::get(values[iterables.size()].ident, this->source);

				}else if(values.empty()){
					return Diagnostic::Location::get(this->reader.peek(-1), this->source);

				}else{
					return Diagnostic::Location::get(values.back().ident, this->source);
				}
			}();

			this->context.emitError(
				"For loop mismatching number of iterables and value parameters",
				location,
				evo::SmallVector<Diagnostic::Info>{
					Diagnostic::Info(std::format("Number of iterables: {}", iterables.size())),
					Diagnostic::Info(std::format("Number of values:    {}", values.size()))
				}
			);

			return Result::Code::ERROR;
		}


		//////////////////
		// attributes

		const Result attributes = this->parse_attribute_block();
		if(attributes.code() == Result::Code::ERROR){ return Result::Code::ERROR; }


		//////////////////
		// block

		const Result block = this->parse_block(BlockLabelRequirement::OPTIONAL);
		if(this->check_result(block, "statement block in for loop").isError()){ return Result::Code::ERROR; }


		//////////////////
		// else block

		auto else_block = std::optional<AST::Node>();
		if(this->reader.at_end() == false && this->reader[this->reader.peek()].kind() == Token::Kind::KEYWORD_ELSE){
			this->reader.skip();

			const Result else_block_result = this->parse_block(BlockLabelRequirement::NOT_ALLOWED);
			if(this->check_result(else_block_result, "else statement block in for loop").isError()){
				return Result::Code::ERROR;
			}

			else_block = else_block_result.value();
		}


		//////////////////
		// done

		return this->source.ast_buffer.createFor(
			keyword, std::move(iterables), std::move(values), attributes.value(), block.value(), else_block
		);
	}


	template<bool IS_WHEN>
	auto Parser::parse_switch() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");

		const Token::ID keyword = this->reader.peek();
		if(this->assert_token(Token::Kind::KEYWORD_SWITCH).isError()){ return Result::Code::ERROR; }

		if(this->expect_num_left(9).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind("("), "before condition in switch statement").isError()){
			return Result::Code::ERROR;
		}

		const Result cond = this->parse_expr();
		if(this->check_result(cond, "condition in switch statement").isError()){ return Result::Code::ERROR; }

		if(this->expect_token(Token::lookupKind(")"), "after condition in switch statement").isError()){
			return Result::Code::ERROR;
		}

		const Result attributes = this->parse_attribute_block();
		if(attributes.code() == Result::Code::ERROR){ return Result::Code::ERROR; }

		if(this->expect_token(Token::lookupKind("{"), "in switch statement").isError()){
			return Result::Code::ERROR;
		}

		using SwitchCaseType = std::conditional<IS_WHEN, AST::WhenSwitch::Case, AST::Switch::Case>::type;

		auto cases = evo::SmallVector<SwitchCaseType>();
		bool has_else_case = false;

		auto close_brace_token_id = std::optional<Token::ID>();

		bool not_at_end_of_switch = true;
		while(not_at_end_of_switch){
			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }

			switch(this->reader[this->reader.peek()].kind()){
				case Token::Kind::KEYWORD_CASE: {
					const Token::ID case_token = this->reader.next();

					if(this->expect_num_left(5).isError()){ return Result::Code::ERROR; }
					if(this->expect_token(Token::lookupKind("("), "before value(s) in switch case").isError()){
						return Result::Code::ERROR;
					}

					auto values = evo::SmallVector<AST::Node>();

					while(true){
						if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
						if(this->reader[this->reader.peek()].kind() == Token::lookupKind(")")){
							if(this->assert_token(Token::lookupKind(")")).isError()){ return Result::Code::ERROR; }
							break;
						}

						const Result case_expr = this->parse_expr();
						if(this->check_result(case_expr, "expression argument inside function call").isError()){
							return Result::Code::ERROR;
						}

						values.emplace_back(case_expr.value());

						// check if ending or should continue
						if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
						const Token::Kind after_arg_next_token_kind = this->reader[this->reader.next()].kind();
						if(after_arg_next_token_kind != Token::lookupKind(",")){
							if(after_arg_next_token_kind != Token::lookupKind(")")){
								this->expected_but_got(
									"[,] at end of case value expression or [)] at end of case expression block",
									this->reader.peek(-1)
								);
								return Result::Code::ERROR;
							}

							break;
						}
					}

					const Result block = this->parse_block(BlockLabelRequirement::NOT_ALLOWED);
					if(this->check_result(block, "case statement block in switch statement").isError()){
						return Result::Code::ERROR;
					}

					cases.emplace_back(case_token, std::move(values), block.value());
				} break;

				case Token::Kind::KEYWORD_ELSE: {
					const Token::ID else_token = this->reader.next();

					if(has_else_case){
						this->context.emitError(
							"Else block was already defined in this [switch] statement",
							Diagnostic::Location::get(this->reader.peek(-1), this->source)
						);
						return Result::Code::ERROR;
					}

					const Result block = this->parse_block(BlockLabelRequirement::NOT_ALLOWED);
					if(this->check_result(block, "else condition statement block in switch statement").isError()){
						return Result::Code::ERROR;
					}

					cases.emplace_back(else_token, evo::SmallVector<AST::Node>(), block.value());
					has_else_case = true;
				} break;

				case Token::lookupKind("}"): {
					not_at_end_of_switch = false;
					close_brace_token_id = this->reader.next();
				} break;

				default: {
					this->expected_but_got("switch case or switch else", this->reader.peek());
					return Result::Code::ERROR;
				} break;
			}
		}

		if(cases.size() < 2){
			if(cases.empty() || has_else_case){
				this->context.emitError(
					"Switch statement has no cases", Diagnostic::Location::get(keyword, this->source)
				);

			}else{
				this->context.emitError(
					"Switch statement has only cases", Diagnostic::Location::get(keyword, this->source)
				);
			}

			return Result::Code::ERROR;
		}

		if constexpr(IS_WHEN){
			return this->source.ast_buffer.createWhenSwitch(
				keyword, *close_brace_token_id, cond.value(), attributes.value(), std::move(cases)
			);
		}else{
			return this->source.ast_buffer.createSwitch(
				keyword, *close_brace_token_id, cond.value(), attributes.value(), std::move(cases)
			);
		}
	}



	template<bool IS_ERROR_DEFER>
	auto Parser::parse_defer() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");

		const Token::ID start_location = this->reader.peek();

		if constexpr(IS_ERROR_DEFER){
			if(this->assert_token(Token::Kind::KEYWORD_ERROR_DEFER).isError()){ return Result::Code::ERROR; }
		}else{
			if(this->assert_token(Token::Kind::KEYWORD_DEFER).isError()){ return Result::Code::ERROR; }
		}

		const Result block = this->parse_block(BlockLabelRequirement::NOT_ALLOWED);
		if(this->check_result(block, "block in defer").isError()){ return Result::Code::ERROR; }

		return this->source.ast_buffer.createDefer(start_location, block.value());
	}


	auto Parser::parse_try_stmt() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");

		if(this->assert_token(Token::Kind::KEYWORD_TRY).isError()){ return Result::Code::ERROR; }
			
		const Result attempt_expr = this->parse_term<TermKind::EXPR>();
		if(this->check_result(attempt_expr, "attempt expression in try/else statement").isError()){
			return Result::Code::ERROR;
		}


		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		if(this->reader[this->reader.peek()].kind() == Token::Kind::KEYWORD_ELSE){
			const Token::ID else_token_id = this->reader.next();

			auto except_params = evo::SmallVector<AST::TryElse::ExceptParam>();

			if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("<")){
				if(this->assert_token(Token::lookupKind("<")).isError()){ return Result::Code::ERROR; }

				while(true){
					if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
					if(this->reader[this->reader.peek()].kind() == Token::lookupKind(">")){
						if(this->assert_token(Token::lookupKind(">")).isError()){ return Result::Code::ERROR; }
						break;
					}

					if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }

					if(this->reader[this->reader.peek()].kind() == Token::lookupKind("_")){
						except_params.emplace_back(this->reader.next(), std::nullopt);

					}else{
						const Result ident = this->parse_ident();
						if(this->check_result(ident, "identifier in except parameter block").isError()){
							return Result::Code::ERROR;
						}

						if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
						if(this->expect_token(Token::lookupKind(":"), "after except parameter identifier").isError()){
							return Result::Code::ERROR;
						}

						const Result type = this->parse_type<TypeKind::EXPLICIT_MAYBE_DEDUCER>();
						if(this->check_result(type, "except parameter type").isError()){
							return Result::Code::ERROR;
						}


						except_params.emplace_back(AST::ASTBuffer::getIdent(ident.value()), type.value());
					}

					// check if ending or should continue
					const Token::Kind after_arg_next_token_kind = this->reader[this->reader.next()].kind();
					if(after_arg_next_token_kind != Token::lookupKind(",")){
						if(after_arg_next_token_kind != Token::lookupKind(">")){
							this->expected_but_got(
								"[,] at end of except parameter or [>] at end of except parameter block",
								this->reader.peek(-1)
							);
							return Result::Code::ERROR;
						}

						break;
					}
				}
			}

			const Result except_block = this->parse_block(BlockLabelRequirement::NOT_ALLOWED);
			if(this->check_result(except_block, "except block in try/else statement").isError()){
				return Result::Code::ERROR;
			}


			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			if(this->expect_token(Token::lookupKind(";"), "at end of try/else statement").isError()){
				return Result::Code::ERROR;
			}


			return this->source.ast_buffer.createTryElse(
				attempt_expr.value(),
				except_block.value(),
				std::move(except_params),
				else_token_id
			);
		}

		this->context.emitError(
			"[try] statements without [else] are currently unsupported",
			Diagnostic::Location::get(attempt_expr.value(), this->source)
		);
		return Result::Code::ERROR;
	}


	auto Parser::parse_unsafe() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");

		if(this->expect_num_left(3).isError()){ return Result::Code::ERROR; }

		const Token::ID start_location = this->reader.peek();

		if(this->assert_token(Token::Kind::KEYWORD_UNSAFE).isError()){ return Result::Code::ERROR; }

		const Result block = this->parse_block(BlockLabelRequirement::NOT_ALLOWED);
		if(this->check_result(block, "block in unsafe").isError()){ return Result::Code::ERROR; }

		return this->source.ast_buffer.createUnsafe(start_location, block.value());
	}



	template<bool IS_STMT>
	auto Parser::parse_asm() -> Result {
		evo::debugAssert(this->check_num_left(2), "Expected at least 2 left");

		const Token::ID start_token = this->reader.peek();

		if constexpr(IS_STMT){
			if(this->assert_token(Token::Kind::KEYWORD_ASM).isError()){ return Result::Code::ERROR; }
		}else{
			if(this->reader[start_token].kind() != Token::Kind::KEYWORD_ASM){ return Result::Code::WRONG_TYPE; }
			this->reader.skip();
		}


		auto params = evo::SmallVector<AST::Asm::Param>();
		if(this->expect_token(Token::lookupKind("("), "asm parameter block").isError()){ return Result::Code::ERROR; }
		while(true){
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind(")")){
				if(this->assert_token(Token::lookupKind(")")).isError()){
					return Result::Code::ERROR;
				}
				break;
			}

			if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }

			const Result ident = this->parse_ident();
			if(this->check_result(ident, "identifier in asm parameter block").isError()){
				return Result::Code::ERROR;
			}

			if(this->expect_token(Token::lookupKind(":"), "after identifier in asm parameter").isError()){
				return Result::Code::ERROR;
			}


			const Result param_type = this->parse_type<TypeKind::EXPLICIT_MAYBE_DEDUCER>();
			if(this->check_result(param_type, "asm parameter type").isError()){
				return Result::Code::ERROR;
			}


			if(this->expect_num_left(4).isError()){ return Result::Code::ERROR; }

			AST::Asm::Param::Kind kind = AST::Asm::Param::Kind::READ;
			switch(this->reader[this->reader.next()].kind()){
				case Token::Kind::KEYWORD_READ: {
					kind = AST::Asm::Param::Kind::READ;
				} break;

				case Token::Kind::KEYWORD_MUT: {
					kind = AST::Asm::Param::Kind::MUT;
				} break;

				case Token::Kind::KEYWORD_IN: {
					kind = AST::Asm::Param::Kind::IN;
				} break;

				default: {
					this->context.emitError(
						"Asm parameters must have an explicit kind",
						Diagnostic::Location::get(this->reader.peek(-1), this->source)
					);
					return Result::Code::ERROR;
				} break;
			}


			if(this->expect_token(Token::Kind::LITERAL_STRING, "asm parameter constraint string").isError()){
				return Result::Code::ERROR;
			}
			const Token::ID param_constraint_str = this->reader.peek(-1);


			if(this->expect_token(Token::lookupKind("="), "after asm parameter type").isError()){
				return Result::Code::ERROR;
			}

			const Result param_arg = this->parse_expr();
			if(this->check_result(param_arg, "argument expression in asm parameter").isError()){
				return Result::Code::ERROR;
			}


			params.emplace_back(
				AST::ASTBuffer::getIdent(ident.value()), param_constraint_str, param_type.value(), param_arg.value(), kind
			);


			if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }

			// check if ending or should continue
			const Token::Kind after_param_next_token_kind = this->reader[this->reader.next()].kind();
			if(after_param_next_token_kind != Token::lookupKind(",")){
				if(after_param_next_token_kind != Token::lookupKind(")")){
					this->expected_but_got(
						"[,] at end of asm parameter or [)] at end of asm parameter block",
						this->reader.peek(-1)
					);
					return Result::Code::ERROR;
				}

				break;
			}
		}


		const Result attributes = this->parse_attribute_block();
		if(attributes.code() == Result::Code::ERROR){ return Result::Code::ERROR; }


		if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind("->"), "before asm return parameters").isError()){
			return Result::Code::ERROR;
		}


		auto ret_params = evo::SmallVector<AST::Asm::RetParam>();
		switch(this->reader[this->reader.peek()].kind()){
			case Token::Kind::TYPE_VOID: {
				this->reader.skip();
			} break;

			case Token::lookupKind("("): {
				this->reader.skip();

				while(true){
					if(this->reader[this->reader.peek()].kind() == Token::lookupKind(")")){
						if(this->assert_token(Token::lookupKind(")")).isError()){
							return Result::Code::ERROR;
						}
						break;
					}


					const Result ident = this->parse_ident();
					if(this->check_result(ident, "identifier in asm parameter block").isError()){
						return Result::Code::ERROR;
					}

					if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
					if(this->expect_token(Token::lookupKind(":"), "after identifier in asm parameter").isError()){
						return Result::Code::ERROR;
					}


					const Result param_type = this->parse_type<TypeKind::EXPLICIT_MAYBE_DEDUCER>();
					if(this->check_result(param_type, "asm parameter type").isError()){
						return Result::Code::ERROR;
					}

					if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
					if(this->expect_token(
						Token::Kind::LITERAL_STRING, "asm return parameter constraint string"
					).isError()){
						return Result::Code::ERROR;
					}
					const Token::ID param_constraint_str = this->reader.peek(-1);


					ret_params.emplace_back(
						AST::ASTBuffer::getIdent(ident.value()), param_constraint_str, param_type.value()
					);


					// check if ending or should continue
					const Token::Kind after_param_next_token_kind = this->reader[this->reader.next()].kind();
					if(after_param_next_token_kind != Token::lookupKind(",")){
						if(after_param_next_token_kind != Token::lookupKind(")")){
							this->expected_but_got(
								"[,] at end of asm return parameter or [)] at end of asm return parameter block",
								this->reader.peek(-1)
							);
							return Result::Code::ERROR;
						}

						break;
					}
				}
			} break;

			default: {
				this->expected_but_got("Asm return parameter block or type `Void`", this->reader.peek());
				return Result::Code::ERROR;
			} break;
		}


		// code

		if constexpr(IS_STMT){
			if(this->expect_num_left(4).isError()){ return Result::Code::ERROR; }
		}else{
			if(this->expect_num_left(3).isError()){ return Result::Code::ERROR; }
		}


		if(this->expect_token(Token::lookupKind("{"), "before asm code string").isError()){
			return Result::Code::ERROR;
		}
		if(this->expect_token(Token::Kind::LITERAL_STRING, "after `{` in asm").isError()){
			return Result::Code::ERROR;
		}

		const Token::ID asm_str = this->reader.peek(-1);
		if(this->expect_token(Token::lookupKind("}"), "after asm code string").isError()){ return Result::Code::ERROR; }

		if constexpr(IS_STMT){
			if(this->expect_token(Token::lookupKind(";"), "at end of asm statement").isError()){
				return Result::Code::ERROR;
			}
		}

		return this->source.ast_buffer.createAsm(
			start_token, asm_str, std::move(params), attributes.value(), std::move(ret_params)
		);
	}



	auto Parser::parse_assignment() -> Result {
		const Token::ID start_location = this->reader.peek();

		{ // special assignments
			const Token::Kind peeked_kind = this->reader[this->reader.peek()].kind();

			if(peeked_kind == Token::lookupKind("_")){
				const Token::ID discard_token_id = this->reader.next();
				
				const Token::ID op_token_id = this->reader.peek();
				if(this->expect_token(Token::lookupKind("="), "in discard assignment").isError()){
					return Result::Code::ERROR;
				}

				const Result value = this->parse_expr();
				if(this->check_result(value, "expression value in discard assignment").isError()){
					return Result::Code::ERROR;
				}

				if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
				if(this->expect_token(Token::lookupKind(";"), "at end of discard assignment").isError()){
					return Result::Code::ERROR;
				}

				return this->source.ast_buffer.createInfix(
					AST::Node(AST::Kind::DISCARD, discard_token_id), op_token_id, value.value()
				);

			}else if(peeked_kind == Token::lookupKind("[")){ // multi assign
				if(this->assert_token(Token::lookupKind("[")).isError()){ return Result::Code::ERROR; }

				auto assignments = evo::SmallVector<AST::Node>();
				while(true){
					if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
					if(this->reader[this->reader.peek()].kind() == Token::lookupKind("]")){
						if(this->assert_token(Token::lookupKind("]")).isError()){ return Result::Code::ERROR; }
						break;
					}

					if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
					const Result assignment = [&]() -> Result {
						if(this->reader[this->reader.peek()].kind() == Token::lookupKind("_")){
							return AST::Node(AST::Kind::DISCARD, this->reader.next());
						}

						return this->parse_expr();
					}();
					if(this->check_result(assignment, "assignment target in multiple assignment").isError()){
						return Result::Code::ERROR;
					}

					assignments.emplace_back(assignment.value());


					// check if ending or should continue
					if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
					const Token::Kind after_ident_next_token_kind = this->reader[this->reader.next()].kind();
					if(after_ident_next_token_kind != Token::lookupKind(",")){
						if(after_ident_next_token_kind != Token::lookupKind("]")){
							this->expected_but_got(
								"[,] after identifier or []] at end of multiple assignemt identifier block",
								this->reader.peek(-1)
							);
							return Result::Code::ERROR;
						}

						break;
					}
				}

				if(assignments.empty()){
					this->context.emitError(
						"Multiple-assignment statements cannot assign to 0 values",
						Diagnostic::Location::get(this->reader.peek(-1), this->source)
					);
					return Result::Code::ERROR;
				}

				if(this->expect_num_left(3).isError()){ return Result::Code::ERROR; }
				if(this->expect_token(Token::lookupKind("="), "in multiple-assignment").isError()){
					return Result::Code::ERROR;
				}

				const Result value = this->parse_expr();
				if(this->check_result(value, "expression value in multiple-assignment").isError()){
					return Result::Code::ERROR;
				}

				if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
				if(this->expect_token(Token::lookupKind(";"), "at end of multiple-assignment").isError()){
					return Result::Code::ERROR;
				}

				return this->source.ast_buffer.createMultiAssign(start_location, std::move(assignments), value.value());
			}
		}



		const Result lhs = this->parse_term<TermKind::EXPR>();
		if(lhs.code() != Result::Code::SUCCESS){ return lhs; }


		if(this->reader.at_end()){
			this->reader.go_back(start_location);
			return Result::Code::WRONG_TYPE;
		}

		const Token::ID op_token_id = this->reader.next();
		switch(this->reader[op_token_id].kind()){
			case Token::lookupKind("="):
			case Token::lookupKind("+="):  case Token::lookupKind("+%="):  case Token::lookupKind("+|="):
			case Token::lookupKind("-="):  case Token::lookupKind("-%="):  case Token::lookupKind("-|="):
			case Token::lookupKind("*="):  case Token::lookupKind("*%="):  case Token::lookupKind("*|="):
			case Token::lookupKind("/="):  case Token::lookupKind("%="):
			case Token::lookupKind("<<="): case Token::lookupKind("<<|="): case Token::lookupKind(">>="):
			case Token::lookupKind("&="):  case Token::lookupKind("|="):   case Token::lookupKind("^="):
				break;

			default: {
				this->reader.go_back(start_location);
				return Result::Code::WRONG_TYPE;
			} break;
		}

		const Result rhs = this->parse_expr();
		if(this->check_result(rhs, "expression value in assignment").isError()){ return Result::Code::ERROR; }

		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind(";"), "at end of assignment").isError()){ return Result::Code::ERROR; }

		return this->source.ast_buffer.createInfix(lhs.value(), op_token_id, rhs.value());
	}



	auto Parser::parse_block(BlockLabelRequirement label_requirement) -> Result {
		const Token::ID start_location = this->reader.peek();

		if(this->check_num_left(2) && this->reader[this->reader.peek()].kind() != Token::lookupKind("{")){
			return Result::Code::WRONG_TYPE;
		}
		this->reader.skip();

		auto label = std::optional<Token::ID>();
		auto outputs = evo::SmallVector<AST::Block::Output>();

		if(this->check_num_left(3) && this->reader[this->reader.peek()].kind() == Token::lookupKind("->")){
			if(label_requirement == BlockLabelRequirement::NOT_ALLOWED){
				this->reader.go_back(start_location);
				return Result::Code::WRONG_TYPE;
			}

			if(this->assert_token(Token::lookupKind("->")).isError()){ return Result::Code::ERROR; }

			const Result label_result = this->parse_ident();
			if(this->check_result(label_result, "identifier in block label definition").isError()){
				return Result::Code::ERROR;
			}
			label = AST::ASTBuffer::getIdent(label_result.value());

			if(this->reader[this->reader.peek()].kind() == Token::lookupKind(":")){
				if(label_requirement == BlockLabelRequirement::OPTIONAL){
					this->context.emitError(
						"This labeled block is not allowed to have outputs",
						Diagnostic::Location::get(this->reader.peek(), this->source),
						evo::SmallVector<Diagnostic::Info>{
							Diagnostic::Info("Note: Only expression blocks may have outputs")
						}
					);
					return Result::Code::ERROR;
				}

				if(this->assert_token(Token::lookupKind(":")).isError()){ return Result::Code::ERROR; }

				if(this->expect_num_left(3).isError()){ return Result::Code::ERROR; }
				if(this->reader[this->reader.peek()].kind() == Token::lookupKind("(")){
					const Token::ID open_paren_loc = this->reader.peek();
					if(this->assert_token(Token::lookupKind("(")).isError()){ return Result::Code::ERROR; }

					while(true){
						if(this->reader[this->reader.peek()].kind() == Token::lookupKind(")")){
							if(this->assert_token(Token::lookupKind(")")).isError()){ return Result::Code::ERROR; }
							break;
						}

						if(this->expect_num_left(3).isError()){ return Result::Code::ERROR; }

						const Result ident = this->parse_ident();
						if(this->check_result(ident, "identifier in expression block output parameter").isError()){
							return Result::Code::ERROR;
						}

						if(this->expect_token(
							Token::lookupKind(":"), "after identifier in expression block output parameter"
						).isError()){
							return Result::Code::ERROR;
						}


						const Result type = this->parse_type<TypeKind::EXPLICIT>();
						if(this->check_result(type, "type in expression block output parameter").isError()){
							return Result::Code::ERROR;
						}

						outputs.emplace_back(AST::ASTBuffer::getIdent(ident.value()), type.value());

						// check if ending or should continue
						if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
						const Token::Kind after_arg_next_token_kind = this->reader[this->reader.next()].kind();
						if(after_arg_next_token_kind != Token::lookupKind(",")){
							if(after_arg_next_token_kind != Token::lookupKind(")")){
								this->expected_but_got(
									"[,] at end of expression block output parameter"
									" or [)] at end of expression block output parameter block",
									this->reader.peek(-1)
								);
								return Result::Code::ERROR;
							}

							break;
						}
					}


					if(outputs.empty()){
						this->context.emitError(
							"Cannot have empty block expression output block",
							Diagnostic::Location::get(open_paren_loc, this->source)
						);
					}
					
				}else{
					const Result type_result = this->parse_type<TypeKind::EXPLICIT>();
					if(this->check_result(type_result, "type in explicitly typed labeled expression block").isError()){
						return Result::Code::ERROR;
					}

					outputs.emplace_back(std::nullopt,type_result.value());
				}

			}else if(label_requirement == BlockLabelRequirement::REQUIRED){
				this->expected_but_got(
					"[:] after label in block expression",
					this->reader.peek(),
					evo::SmallVector<Diagnostic::Info>{
						Diagnostic::Info("Note: block expressions must declare the return parameters")
				}
				);
				return Result::Code::ERROR;
			}

		}else if(label_requirement == BlockLabelRequirement::REQUIRED){
			this->reader.go_back(start_location);
			return Result::Code::WRONG_TYPE;
		}

		auto statements = evo::SmallVector<AST::Node>();

		auto end_location = std::optional<Token::ID>();

		while(true){
			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }

			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("}")){
				end_location = this->reader.next();
				break;
			}

			const Result stmt = this->parse_stmt();
			if(this->check_result(stmt, "statement in statement block").isError()){ return Result::Code::ERROR; }

			statements.emplace_back(stmt.value());
		}

		return this->source.ast_buffer.createBlock(
			start_location, *end_location, std::move(label), std::move(outputs), std::move(statements)
		);
	}


	template<Parser::TypeKind KIND>
	auto Parser::parse_type() -> Result {
		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }

		const Token::ID start_location = this->reader.peek();
		bool is_primitive = true;
		bool is_type_deducer = false;
		switch(this->reader[start_location].kind()){
			case Token::Kind::TYPE_VOID:         case Token::Kind::TYPE_INT:           case Token::Kind::TYPE_ISIZE:
			case Token::Kind::TYPE_I_N:          case Token::Kind::TYPE_UINT:          case Token::Kind::TYPE_USIZE:
			case Token::Kind::TYPE_UI_N:         case Token::Kind::TYPE_F16:           case Token::Kind::TYPE_F32:
			case Token::Kind::TYPE_F64:          case Token::Kind::TYPE_F80:           case Token::Kind::TYPE_F128:
			case Token::Kind::TYPE_BYTE:         case Token::Kind::TYPE_BOOL:          case Token::Kind::TYPE_BOOL32:
			case Token::Kind::TYPE_CHAR:         case Token::Kind::TYPE_RAWPTR:        case Token::Kind::TYPE_TYPEID:
			case Token::Kind::TYPE_C_WCHAR:      case Token::Kind::TYPE_C_SHORT:       case Token::Kind::TYPE_C_USHORT:
			case Token::Kind::TYPE_C_INT:        case Token::Kind::TYPE_C_UINT:        case Token::Kind::TYPE_C_LONG:
			case Token::Kind::TYPE_C_ULONG:      case Token::Kind::TYPE_C_LONG_LONG:
			case Token::Kind::TYPE_C_ULONG_LONG: case Token::Kind::TYPE_C_LONG_DOUBLE:
				break;

			case Token::Kind::KEYWORD_TYPE: {
				is_primitive = false;

				if(this->expect_num_left(4).isError()){ return Result::Code::ERROR; }
				if(this->reader[this->reader.peek(1)].kind() != Token::lookupKind("(")){
					this->expected_but_got(
						"[(] after type ID converter keyword [type]",
						this->reader.peek(1),
						evo::SmallVector<Diagnostic::Info>{Diagnostic::Info("Did you mean `Type`?")}
					);
					return Result::Code::ERROR;
				}
			} break;

			case Token::Kind::TYPE_TYPE: {
				if(this->reader[this->reader.peek(1)].kind() == Token::lookupKind("(")){
					this->context.emitError(
						"Unexpected [(] after `Type`",
						Diagnostic::Location::get(this->reader.peek(1), this->source),
						Diagnostic::Info("Did you mean `type`?")
					);
					return Result::Code::ERROR;
				}
			} break;

			case Token::Kind::IDENT:     case Token::Kind::ESCAPE_IDENT: case Token::Kind::INTRINSIC:
			case Token::lookupKind("["): case Token::Kind::KEYWORD_FUNC: case Token::Kind::KEYWORD_IMPL:
			case Token::Kind::TYPE_THIS: {
				is_primitive = false;
			} break;

			case Token::Kind::DEDUCER: case Token::Kind::ANONYMOUS_DEDUCER: {
				is_primitive = false;
				is_type_deducer = true;
			} break;

			default: return Result::Code::WRONG_TYPE;
		}

		const Result base_type_res = [&]() {
			if(is_primitive){
				const Token::ID base_type_token_id = this->reader.next();

				if(this->check_num_left(1)){
					const Token& peeked_token = this->reader[this->reader.peek()];
					if(peeked_token.kind() == Token::lookupKind(".*")){
						const Diagnostic::Info diagnostics_info = [](){
							if constexpr(
								KIND == TypeKind::AS_TYPE
								|| KIND == TypeKind::TEMPLATE_ARG
								|| KIND == TypeKind::TEMPLATE_ARG_MAYBE_DEDUCER
							){
								return Diagnostic::Info(
									"Did you mean to put parentheses around the preceding [as] operation?"
								);
							}else{
								return Diagnostic::Info("Did you mean pointer ([*]) instead?");
							}
						}();

						this->context.emitError(
							"A dereference operator ([.*]) should not follow a type",
							Diagnostic::Location::get(this->reader.peek(), this->source),
							evo::SmallVector<Diagnostic::Info>{diagnostics_info}
						);
						return Result(Result::Code::ERROR);

					}else if(peeked_token.kind() == Token::lookupKind(".?")){
						const Diagnostic::Info diagnostics_info = [](){
							if constexpr(
								KIND == TypeKind::AS_TYPE
								|| KIND == TypeKind::TEMPLATE_ARG
								|| KIND == TypeKind::TEMPLATE_ARG_MAYBE_DEDUCER
							){
								return Diagnostic::Info(
									"Did you mean to put parentheses around the preceding [as] operation?"
								);
							}else{
								return Diagnostic::Info("Did you mean optional ([?]) instead?");
							}
						}();

						this->context.emitError(
							"A unwrap operator ([.?]) should not follow a type",
							Diagnostic::Location::get(this->reader.peek(), this->source),
							evo::SmallVector<Diagnostic::Info>{diagnostics_info}
						);
						return Result(Result::Code::ERROR);
					}
				}

				return Result(AST::Node(AST::Kind::PRIMITIVE_TYPE, base_type_token_id));

			}else if(is_type_deducer){
				if constexpr(
					KIND == TypeKind::EXPLICIT_MAYBE_ANONYMOUS_DEDUCER
					|| KIND == TypeKind::TEMPLATE_ARG_MAYBE_ANONYMOUS_DEDUCER
				){
					if(this->reader[this->reader.peek()].kind() == Token::Kind::DEDUCER){
						this->context.emitError(
							"Named type deducers are not allowed here",
							Diagnostic::Location::get(this->reader.peek(), this->source)
						);
						return Result(Result::Code::ERROR);
					}

					return Result(AST::Node(AST::Kind::DEDUCER, this->reader.next()));

				}else if constexpr(
					KIND == TypeKind::EXPLICIT_MAYBE_DEDUCER || KIND == TypeKind::TEMPLATE_ARG_MAYBE_DEDUCER
				){
					return Result(AST::Node(AST::Kind::DEDUCER, this->reader.next()));

				}else{
					this->context.emitError(
						"Type deducers are not allowed here",
						Diagnostic::Location::get(this->reader.peek(), this->source)
					);
					return Result(Result::Code::ERROR);
				}

			}else if(this->reader[start_location].kind() == Token::Kind::KEYWORD_TYPE){
				if(this->assert_token(Token::Kind::KEYWORD_TYPE).isError()){ return Result(Result::Code::ERROR); }
				if(this->assert_token(Token::lookupKind("(")).isError()){ return Result(Result::Code::ERROR); }

				const Result type_id_expr = this->parse_expr();
				if(this->check_result(type_id_expr, "expression in TypeID converter").isError()){
					return Result(Result::Code::ERROR);
				}

				if(this->expect_num_left(1).isError()){ return Result(Result::Code::ERROR); }
				if(this->expect_token(Token::lookupKind(")"), "after expression in TypeID converter").isError()){
					return Result(Result::Code::ERROR);
				}

				return Result(this->source.ast_buffer.createTypeIDConverter(start_location, type_id_expr.value()));

			}else if(this->reader[start_location].kind() == Token::lookupKind("[")){
				const Token::ID open_bracket = this->reader.next();

				const Result elem_type = this->parse_type<get_sub_type_kind(KIND)>();
				if(this->check_result(elem_type, "element type in array type").isError()){
					return Result(Result::Code::ERROR);
				}

				if(this->expect_num_left(3).isError()){ return Result(Result::Code::ERROR); }
				if(this->expect_token(Token::lookupKind(":"), "after element type in array type").isError()){
					return Result(Result::Code::ERROR);
				}


				bool is_ref = false;
				bool is_mutable_ref = false;
				auto last_ptr_dimension = std::optional<Token::ID>();

				auto dimensions = evo::SmallVector<std::optional<AST::Node>>();


				switch(this->reader[this->reader.peek()].kind()){
					case Token::lookupKind("*"): {
						is_ref = true;
						this->reader.skip();

						if(this->reader[this->reader.peek()].kind() == Token::Kind::KEYWORD_MUT){
							is_mutable_ref = true;
							this->reader.skip();
						}

						if(
							this->check_num_left(3)
							&& this->reader[this->reader.peek()].kind() == Token::lookupKind("(")
						){
							this->reader.skip();

							while(true){
								if(this->expect_num_left(2).isError()){ return Result(Result::Code::ERROR); }

								switch(this->reader[this->reader.peek()].kind()){
									case Token::Kind::DEDUCER: {
										if constexpr(
											KIND == TypeKind::EXPLICIT_MAYBE_DEDUCER
											|| KIND == TypeKind::TEMPLATE_ARG_MAYBE_DEDUCER
										){
											dimensions.emplace_back(AST::Node(AST::Kind::DEDUCER, this->reader.next()));
										}else{
											this->context.emitError(
												"Type deducers are not allowed here",
												Diagnostic::Location::get(this->reader.peek(), this->source)
											);
											return Result(Result::Code::ERROR);
										}
									} break;

									case Token::Kind::ANONYMOUS_DEDUCER: {
										if constexpr(
											KIND == TypeKind::EXPLICIT_MAYBE_DEDUCER
											|| KIND == TypeKind::EXPLICIT_MAYBE_ANONYMOUS_DEDUCER
											|| KIND == TypeKind::TEMPLATE_ARG_MAYBE_DEDUCER
										){
											dimensions.emplace_back(AST::Node(AST::Kind::DEDUCER, this->reader.next()));
										}else{
											this->context.emitError(
												"Anonymous Type deducers are not allowed here",
												Diagnostic::Location::get(this->reader.peek(), this->source)
											);
											return Result(Result::Code::ERROR);
										}
									} break;

									case Token::lookupKind("*"): {
										this->reader.skip();
										dimensions.emplace_back();
									} break;

									default: {
										const Result dimension = this->parse_expr();
										if(this->check_result(
											dimension, "dimension(s) in array reference type"
										).isError()){
											return Result(Result::Code::ERROR);
										}

										dimensions.emplace_back(dimension.value());

										if(this->expect_num_left(2).isError()){ return Result(Result::Code::ERROR); }
									} break;
								}

								if(this->reader[this->reader.peek()].kind() != Token::lookupKind(",")){
									break;
								}else{
									this->reader.skip();
								}
							}

							if(this->expect_num_left(1).isError()){ return Result(Result::Code::ERROR); }

							if(this->expect_token(
								Token::lookupKind(")"), "at end of array reference dimensions"
							).isError()){
								return Result(Result::Code::ERROR);
							}
						}else{
							dimensions.emplace_back();
						}
					} break;

					default: {
						while(true){
							if(this->expect_num_left(3).isError()){ return Result(Result::Code::ERROR); }

							switch(this->reader[this->reader.peek()].kind()){
								case Token::Kind::DEDUCER: {
									if constexpr(
										KIND == TypeKind::EXPLICIT_MAYBE_DEDUCER
										|| KIND == TypeKind::TEMPLATE_ARG_MAYBE_DEDUCER
									){
										dimensions.emplace_back(AST::Node(AST::Kind::DEDUCER, this->reader.next()));
									}else{
										this->context.emitError(
											"Type deducers are not allowed here",
											Diagnostic::Location::get(this->reader.peek(), this->source)
										);
										return Result(Result::Code::ERROR);
									}
								} break;

								case Token::Kind::ANONYMOUS_DEDUCER: {
									if constexpr(
										KIND == TypeKind::EXPLICIT_MAYBE_DEDUCER
										|| KIND == TypeKind::EXPLICIT_MAYBE_ANONYMOUS_DEDUCER
										|| KIND == TypeKind::TEMPLATE_ARG_MAYBE_DEDUCER
									){
										dimensions.emplace_back(AST::Node(AST::Kind::DEDUCER, this->reader.next()));
									}else{
										this->context.emitError(
											"Anonymous Type deducers are not allowed here",
											Diagnostic::Location::get(this->reader.peek(), this->source)
										);
										return Result(Result::Code::ERROR);
									}
								} break;

								default: {
									const Result dimension = this->parse_expr();
									if(this->check_result(dimension, "dimension(s) in array type").isError()){
										return Result(Result::Code::ERROR);
									}

									dimensions.emplace_back(dimension.value());

									if(this->expect_num_left(2).isError()){ return Result(Result::Code::ERROR); }
								} break;
							}

							if(this->reader[this->reader.peek()].kind() != Token::lookupKind(",")){
								break;
							}else{
								this->reader.skip();
							}
						}
					} break;
				}

				auto terminator = std::optional<AST::Node>();
				if(this->check_num_left(3) && this->reader[this->reader.peek()].kind() == Token::lookupKind(";")){
					if(this->assert_token(Token::lookupKind(";")).isError()){ return Result(Result::Code::ERROR); }

					if(
						this->reader[this->reader.peek()].kind() == Token::Kind::DEDUCER
						|| this->reader[this->reader.peek()].kind() == Token::Kind::ANONYMOUS_DEDUCER
					){
						terminator = AST::Node(AST::Kind::DEDUCER, this->reader.next());

					}else{
						const Result terminator_result = this->parse_expr();
						if(this->check_result(terminator_result, "array terminator expression after [;]").isError()){
							return Result(Result::Code::ERROR);
						}

						if(dimensions.size() > 1){
							this->context.emitError(
								"Multi-dimentional array type cannot have a terminator",
								Diagnostic::Location::get(terminator_result.value(), this->source)
							);
							return Result(Result::Code::ERROR);
						}

						terminator = terminator_result.value();
					}
				}

				if(this->expect_num_left(1).isError()){ return Result(Result::Code::ERROR); }
				if(this->expect_token(Token::lookupKind("]"), "at end of array type").isError()){
					return Result(Result::Code::ERROR);
				}

				if(is_ref){
					return Result(
						this->source.ast_buffer.createArrayType(
							open_bracket, elem_type.value(), std::move(dimensions), terminator, is_mutable_ref
						)
					);

				}else{
					return Result(
						this->source.ast_buffer.createArrayType(
							open_bracket, elem_type.value(), std::move(dimensions), terminator, std::nullopt
						)
					);
				}

			}else if(this->reader[start_location].kind() == Token::Kind::KEYWORD_FUNC){
				if(this->assert_token(Token::Kind::KEYWORD_FUNC).isError()){ return Result(Result::Code::ERROR); }

				if(this->expect_num_left(5).isError()){ return Result(Result::Code::ERROR); }
				if(this->expect_token(Token::lookupKind("("), "parameter type list in function type").isError()){
					return Result(Result::Code::ERROR);
				}

				auto params = evo::SmallVector<AST::FuncType::Param>();
				while(true){
					if(this->expect_num_left(1).isError()){ return Result(Result::Code::ERROR); }
					if(this->reader[this->reader.peek()].kind() == Token::lookupKind(")")){
						this->reader.skip();
						break;
					}


					const Result param_type = this->parse_type<get_sub_type_kind(KIND)>();
					if(this->check_result(param_type, "parameter type in function type").isError()){
						return Result(Result::Code::ERROR);
					}


					if(this->expect_num_left(3).isError()){ return Result(Result::Code::ERROR); }
					auto param_kind = std::optional<AST::FuncType::Param::Kind>();
					switch(this->reader[this->reader.peek()].kind()){
						case Token::Kind::KEYWORD_READ: {
							this->reader.skip();
							param_kind = AST::FuncType::Param::Kind::READ;
						} break;

						case Token::Kind::KEYWORD_MUT: {
							this->reader.skip();
							param_kind = AST::FuncType::Param::Kind::MUT;
						} break;

						case Token::Kind::KEYWORD_IN: {
							this->reader.skip();
							param_kind = AST::FuncType::Param::Kind::IN;
						} break;

						default: {
							param_kind = AST::FuncType::Param::Kind::READ;
						} break;
					}

					params.emplace_back(param_type.value(), *param_kind);


					// check if ending or should continue
					const Token::Kind after_param_next_token_kind = this->reader[this->reader.next()].kind();
					if(after_param_next_token_kind != Token::lookupKind(",")){
						if(after_param_next_token_kind != Token::lookupKind(")")){
							this->expected_but_got(
								"[,] at end of function type parameter or [)] at end of function type parameters block",
								this->reader.peek(-1)
							);
							return Result(Result::Code::ERROR);
						}

						break;
					}
				}

				const Result attributes = this->parse_attribute_block();
				if(attributes.code() == Result::Code::ERROR){ return Result(Result::Code::ERROR); }

				if(this->expect_num_left(2).isError()){ return Result(Result::Code::ERROR); }
				if(this->expect_token(Token::lookupKind("->"), "before return type(s) of function type").isError()){
					return Result(Result::Code::ERROR);
				}


				auto return_types = evo::SmallVector<AST::Node>();
				bool has_named_returns = false;
				if(this->reader[this->reader.peek()].kind() == Token::lookupKind("(")){
					this->reader.skip();
					has_named_returns = true;

					while(true){
						if(this->reader[this->reader.peek()].kind() == Token::lookupKind(")")){
							this->reader.skip();
							break;
						}


						const Result return_type = this->parse_type<get_sub_type_kind(KIND)>();
						if(this->check_result(return_type, "parameter type in function type").isError()){
							return Result(Result::Code::ERROR);
						}

						return_types.emplace_back(return_type.value());


						// check if ending or should continue
						if(this->expect_num_left(2).isError()){ return Result(Result::Code::ERROR); }
						const Token::Kind after_param_next_token_kind = this->reader[this->reader.next()].kind();
						if(after_param_next_token_kind != Token::lookupKind(",")){
							if(after_param_next_token_kind != Token::lookupKind(")")){
								this->expected_but_got(
									"[,] at end of function type return type "
										"or [)] at end of function type return types",
									this->reader.peek(-1)
								);
								return Result(Result::Code::ERROR);
							}

							break;
						}
					}

				}else{
					const Result ret_type = this->parse_type<get_sub_type_kind(KIND)>();
					if(this->check_result(ret_type, "return type in function type").isError()){
						return Result(Result::Code::ERROR);
					}

					return_types.emplace_back(ret_type.value());
				}



				auto error_types = evo::SmallVector<AST::Node>();
				if(this->check_num_left(3) && this->reader[this->reader.peek()].kind() == Token::lookupKind("<")){
					this->reader.skip();
					while(true){
						if(this->reader[this->reader.peek()].kind() == Token::lookupKind(">")){
							if(this->assert_token(Token::lookupKind(">")).isError()){
								return Result(Result::Code::ERROR);
							}
							break;
						}


						const Result error_type = this->parse_type<get_sub_type_kind(KIND)>();
						if(this->check_result(error_type, "error type in function type").isError()){
							return Result(Result::Code::ERROR);
						}

						error_types.emplace_back(error_type.value());


						// check if ending or should continue
						const Token::Kind after_param_next_token_kind = this->reader[this->reader.next()].kind();
						if(after_param_next_token_kind != Token::lookupKind(",")){
							if(after_param_next_token_kind != Token::lookupKind(">")){
								this->expected_but_got(
									"[,] at end of function type error type "
										"or [>] at end of function type error types",
									this->reader.peek(-1)
								);
								return Result(Result::Code::ERROR);
							}

							break;
						}
					}
				}

				return Result(
					this->source.ast_buffer.createFuncType(
						start_location,
						std::move(params),
						attributes.value(),
						std::move(return_types),
						std::move(error_types),
						has_named_returns
					)
				);

			}else if(this->reader[start_location].kind() == Token::Kind::KEYWORD_IMPL){
				if(this->assert_token(Token::Kind::KEYWORD_IMPL).isError()){ return Result(Result::Code::ERROR); }

				if(this->expect_num_left(3).isError()){ return Result(Result::Code::ERROR); }

				if(this->reader[this->reader.peek()].kind() == Token::lookupKind("*")){
					this->reader.skip();

					const bool is_mut = [&]() -> bool {
						if(this->reader[this->reader.peek()].kind() == Token::Kind::KEYWORD_MUT){
							this->reader.skip();
							return true;
						}

						return false;
					}();

					if(this->expect_token(Token::lookupKind("("), "in interface pointer map").isError()){
						return Result(Result::Code::ERROR);
					}

					const Result underlying_type_result = this->parse_type<get_sub_type_kind(KIND)>();
					if(this->check_result(
						underlying_type_result, "underlying type in interface pointer map"
					).isError()){
						return Result(Result::Code::ERROR);
					}


					if(this->expect_num_left(3).isError()){ return Result(Result::Code::ERROR); }
					const Token::ID colon_token = this->reader.next();
					if(this->reader[colon_token].kind() != Token::lookupKind(":")){
						this->expected_but_got("[:] after underlying type in interface map", colon_token);
						return Result(Result::Code::ERROR);
					}


					const Result interface_type_result = this->parse_type<get_sub_type_kind(KIND)>();
					if(this->check_result(
						interface_type_result, "interface type in interface pointer map"
					).isError()){
						return Result(Result::Code::ERROR);
					}

					if(this->expect_num_left(1).isError()){ return Result(Result::Code::ERROR); }
					if(this->expect_token(Token::lookupKind(")"), "at end of interface pointer map").isError()){
						return Result(Result::Code::ERROR);
					}

					return Result(
						this->source.ast_buffer.createInterfaceMap(
							AST::InterfaceMap::Ptr(underlying_type_result.value(), is_mut),
							colon_token,
							interface_type_result.value()
						)
					);
				}



				if(this->expect_token(Token::lookupKind("("), "in interface map").isError()){
					return Result(Result::Code::ERROR);
				}


				auto underlying_type = std::optional<
					evo::Variant<AST::InterfaceMap::Polymorphic, AST::InterfaceMap::Ptr, AST::Node>
				>();

				if(this->reader[this->reader.peek()].kind() == Token::lookupKind("*")){
					this->reader.skip();

					if(this->reader[this->reader.peek()].kind() == Token::Kind::KEYWORD_MUT){
						underlying_type = AST::InterfaceMap::Polymorphic(true);
						this->reader.skip();
					}else{
						underlying_type = AST::InterfaceMap::Polymorphic(false);
					}

				}else{
					const Result underlying_type_result = this->parse_type<get_sub_type_kind(KIND)>();
					if(this->check_result(underlying_type_result, "underlying type in interface map").isError()){
						return Result(Result::Code::ERROR);
					}

					underlying_type = underlying_type_result.value();
				}


				if(this->expect_num_left(3).isError()){ return Result(Result::Code::ERROR); }
				const Token::ID colon_token = this->reader.next();
				if(this->reader[colon_token].kind() != Token::lookupKind(":")){
					this->expected_but_got("[:] after underlying type in interface map", colon_token);
					return Result(Result::Code::ERROR);
				}


				const Result target_interface = this->parse_type<get_sub_type_kind(KIND)>();
				if(this->check_result(target_interface, "target interface in interface map").isError()){
					return Result(Result::Code::ERROR);
				}


				if(this->expect_num_left(1).isError()){ return Result(Result::Code::ERROR); }
				if(this->expect_token(Token::lookupKind(")"), "at end of interface map").isError()){
					return Result(Result::Code::ERROR);
				}

				return Result(
					this->source.ast_buffer.createInterfaceMap(*underlying_type, colon_token, target_interface.value())
				);

			}else{
				if constexpr(KIND == TypeKind::EXPLICIT){
					return this->parse_term<TermKind::EXPLICIT_TYPE>();

				}else if constexpr(KIND == TypeKind::EXPLICIT_MAYBE_DEDUCER){
					return this->parse_term<TermKind::EXPLICIT_TYPE_MAYBE_DEDUCER>();

				}else if constexpr(KIND == TypeKind::EXPLICIT_MAYBE_ANONYMOUS_DEDUCER){
					return this->parse_term<TermKind::EXPLICIT_TYPE_MAYBE_ANONYMOUS_DEDUCER>();

				}else if constexpr(KIND == TypeKind::AS_TYPE){
					return this->parse_term<TermKind::AS_TYPE>();

				}else if constexpr(KIND == TypeKind::TEMPLATE_ARG){
					return this->parse_term<TermKind::TEMPLATE_ARG>();

				}else if constexpr(KIND == TypeKind::TEMPLATE_ARG_MAYBE_DEDUCER){
					return this->parse_term<TermKind::TEMPLATE_ARG_MAYBE_DEDUCER>();

				}else if constexpr(KIND == TypeKind::TEMPLATE_ARG_MAYBE_ANONYMOUS_DEDUCER){
					return this->parse_term<TermKind::TEMPLATE_ARG_MAYBE_ANONYMOUS_DEDUCER>();

				}else{
					static_assert(false, "Unknown TypeKind");
				}
			}
		}();

		if(base_type_res.code() == Result::Code::ERROR){
			return Result::Code::ERROR;
		}else if(base_type_res.code() == Result::Code::WRONG_TYPE){
			if(this->reader.peek() != start_location){
				this->reader.go_back(start_location);
			}
			return Result::Code::WRONG_TYPE;
		}


		auto qualifiers = evo::SmallVector<AST::Type::Qualifier>();
		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		Token::ID potential_backup_location = this->reader.peek();
		bool continue_looking_for_qualifiers = true;
		while(continue_looking_for_qualifiers){
			continue_looking_for_qualifiers = false;
			bool is_ptr = false;
			bool is_mut = false;
			bool is_optional = false;
			bool is_uninit = false;

			if(this->check_num_left(1) == false){ break; }
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("*")){
				continue_looking_for_qualifiers = true;
				is_ptr = true;
				potential_backup_location = this->reader.next();
				
				if(this->check_num_left(1) == false){ break; }
				if(this->reader[this->reader.peek()].kind() == Token::Kind::KEYWORD_MUT){
					is_mut = true;
					potential_backup_location = this->reader.next();

				}else if(this->reader[this->reader.peek()].kind() == Token::Kind::KEYWORD_UNINIT){
					is_uninit = true;
					potential_backup_location = this->reader.next();
				}
			}

			if(this->check_num_left(1) == false){ break; }
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("?")){
				continue_looking_for_qualifiers = true;
				is_optional = true;
				if(this->assert_token(Token::lookupKind("?")).isError()){ return Result::Code::ERROR; }
			}

			if(continue_looking_for_qualifiers){
				qualifiers.emplace_back(is_ptr, is_mut, is_uninit, is_optional);
			}
		}


		if constexpr(
			KIND == TypeKind::AS_TYPE
			|| KIND == TypeKind::TEMPLATE_ARG
			|| KIND == TypeKind::TEMPLATE_ARG_MAYBE_DEDUCER
			|| KIND == TypeKind::TEMPLATE_ARG_MAYBE_ANONYMOUS_DEDUCER
		){
			// make sure exprs like `a as Int * b` gets parsed like `(a as Int) * b`
			if(qualifiers.empty() == false && qualifiers.back().isOptional == false){
				switch(this->reader[this->reader.peek()].kind()){
					case Token::Kind::IDENT:
					case Token::Kind::ESCAPE_IDENT:
					case Token::lookupKind("("):
					case Token::Kind::LITERAL_BOOL:
					case Token::Kind::LITERAL_INT:
					case Token::Kind::LITERAL_FLOAT:
					case Token::Kind::LITERAL_STRING:
					case Token::Kind::LITERAL_CHAR:
					case Token::Kind::KEYWORD_NEW: 
					case Token::lookupKind("{"): {
						qualifiers.pop_back();
						this->reader.go_back(potential_backup_location);
					} break;
				}
			}

			// just an ident or infix
			if constexpr(
				KIND == TypeKind::TEMPLATE_ARG
				|| KIND == TypeKind::TEMPLATE_ARG_MAYBE_DEDUCER
				|| KIND == TypeKind::TEMPLATE_ARG_MAYBE_ANONYMOUS_DEDUCER
			){
				if(
					qualifiers.empty()
					&& (
							base_type_res.value().kind() == AST::Kind::IDENT
							|| base_type_res.value().kind() == AST::Kind::INFIX
						)
				){
					this->reader.go_back(start_location);
					return Result::Code::WRONG_TYPE;
				}
			}
		}

		return this->source.ast_buffer.createType(base_type_res.value(), std::move(qualifiers));
	}



	auto Parser::parse_expr() -> Result {
		Result result = this->parse_uninit();
		if(result.code() != Result::Code::WRONG_TYPE){ return result; }

		result = this->parse_zeroinit();
		if(result.code() != Result::Code::WRONG_TYPE){ return result; }

		return this->parse_sub_expr();
	}

	auto Parser::parse_sub_expr() -> Result {
		return this->parse_infix_expr();
	}



	[[nodiscard]] static constexpr auto get_infix_op_precedence(Token::Kind kind) -> int {
		switch(kind){
			case Token::lookupKind("||"):      return 1;
			case Token::lookupKind("&&"):      return 1;

			case Token::lookupKind("=="):      return 2;
			case Token::lookupKind("!="):      return 2;
			case Token::lookupKind("<"):       return 2;
			case Token::lookupKind("<="):      return 2;
			case Token::lookupKind(">"):       return 2;
			case Token::lookupKind(">="):      return 2;

			case Token::lookupKind("&"):       return 3;
			case Token::lookupKind("|"):       return 3;
			case Token::lookupKind("^"):       return 3;

			case Token::lookupKind("<<"):      return 4;
			case Token::lookupKind("<<|"):     return 4;
			case Token::lookupKind(">>"):      return 4;

			case Token::lookupKind("+"):       return 5;
			case Token::lookupKind("+%"):      return 5;
			case Token::lookupKind("+|"):      return 5;
			case Token::lookupKind("-"):       return 5;
			case Token::lookupKind("-%"):      return 5;
			case Token::lookupKind("-|"):      return 5;
			case Token::lookupKind("++"):      return 5;

			case Token::lookupKind("*"):       return 6;
			case Token::lookupKind("*%"):      return 6;
			case Token::lookupKind("*|"):      return 6;
			case Token::lookupKind("/"):       return 6;
			case Token::lookupKind("%"):       return 6;

			case Token::Kind::KEYWORD_AS:      return 7;
			case Token::Kind::KEYWORD_OR_ELSE: return 7;
		}

		return -1;
	}


	auto Parser::parse_infix_expr() -> Result {
		const Result lhs_result = this->parse_prefix_expr();
		if(lhs_result.code() != Result::Code::SUCCESS){ return lhs_result; }

		return this->parse_infix_expr_impl(lhs_result.value(), 0);
	}


	auto Parser::parse_infix_expr_impl(AST::Node lhs, int prec_level) -> Result {
		if(this->reader.at_end()){ return lhs; }

		const Token::ID peeked_op_token_id = this->reader.peek();
		const Token::Kind peeked_op_kind = this->reader[peeked_op_token_id].kind();

		const int next_op_prec = get_infix_op_precedence(peeked_op_kind);

		// if not an infix operator or is same or lower precedence
		// 		next_op_prec == -1 if its not an infix op
		//   	< to maintain operator precedence
		// 		<= to prevent `a + b + c` from being parsed as `a + (b + c)`
		if(next_op_prec <= prec_level){ return lhs; }

		if(this->assert_token(peeked_op_kind).isError()){ return Result::Code::ERROR; }

		const Result rhs_result = [&](){
			if(peeked_op_kind == Token::Kind::KEYWORD_AS){
				const Result type_result = this->parse_type<TypeKind::AS_TYPE>();
				if(this->check_result(type_result, "type after [as] operator").isError()){
					return Result(Result::Code::ERROR);
				}

				if(this->reader[this->reader.peek()].kind() == Token::lookupKind(".*")){
					this->context.emitError(
						"A dereference operator ([.*]) should not follow a type",
						Diagnostic::Location::get(this->reader.peek(), this->source),
						evo::SmallVector<Diagnostic::Info>{
							Diagnostic::Info("Did you mean to put parentheses around the preceding [as] operation?")
						}
					);
					return Result(Result::Code::ERROR);

				}else if(this->reader[this->reader.peek()].kind() == Token::lookupKind(".?")){
					this->context.emitError(
						"A dereference operator ([.?]) should not follow a type",
						Diagnostic::Location::get(this->reader.peek(), this->source),
						evo::SmallVector<Diagnostic::Info>{
							Diagnostic::Info("Did you mean to put parentheses around the preceding [as] operation?")
						}
					);
					return Result(Result::Code::ERROR);
				}

				return type_result;
			}
			
			const Result next_part_of_expr = this->parse_prefix_expr();
			if(next_part_of_expr.code() != Result::Code::SUCCESS){ return next_part_of_expr; }

			return this->parse_infix_expr_impl(next_part_of_expr.value(), next_op_prec);
		}();

		if(rhs_result.code() != Result::Code::SUCCESS){ return rhs_result; }

		const AST::Node created_infix_expr = 
			this->source.ast_buffer.createInfix(lhs, peeked_op_token_id, rhs_result.value());

		return this->parse_infix_expr_impl(created_infix_expr, prec_level);
	}



	auto Parser::parse_prefix_expr() -> Result {
		if(this->reader.at_end()){ return Result::Code::WRONG_TYPE; }

		const Token::ID op_token_id = this->reader.peek();
		const Token::Kind op_token_kind = this->reader[op_token_id].kind();

		switch(op_token_kind){
			case Token::lookupKind("&"):
			case Token::Kind::KEYWORD_COPY:
			case Token::Kind::KEYWORD_MOVE:
			case Token::Kind::KEYWORD_FORWARD:
			case Token::lookupKind("-"):
			case Token::lookupKind("!"):
			case Token::lookupKind("~"):
				break;

			case Token::Kind::KEYWORD_NEW:
				return this->parse_new_expr();

			case Token::Kind::KEYWORD_TRY:
				return this->parse_try_expr();

			default:
				return this->parse_term<TermKind::EXPR>();
		}

		if(this->assert_token(op_token_kind).isError()){ return Result::Code::ERROR; }

		const Result rhs = this->parse_term<TermKind::EXPR>();
		if(this->check_result(
			rhs, std::format("valid sub-expression on right-hand side of prefix [{}] operator", op_token_kind)
		).isError()){
			return Result::Code::ERROR;
		}

		return this->source.ast_buffer.createPrefix(op_token_id, rhs.value());
	}


	auto Parser::parse_new_expr() -> Result {
		evo::debugAssert(this->reader.at_end() == false, "Expected to not be at EOF");

		const Token::ID keyword_new = this->reader.peek();
		if(this->assert_token(Token::Kind::KEYWORD_NEW).isError()){ return Result::Code::ERROR; }
			
		const Result type = this->parse_type<TypeKind::EXPLICIT>();
		if(this->check_result(type, "type in new expression").isError()){ return Result::Code::ERROR; }

		if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
		switch(this->reader[this->reader.peek()].kind()){
			case Token::lookupKind("("): {
				evo::Result<evo::SmallVector<AST::FuncCall::Arg>> args = this->parse_func_call_args();
				if(args.isError()){ return Result::Code::ERROR; }

				return this->source.ast_buffer.createNew(keyword_new, type.value(), std::move(args.value()));
			} break;

			case Token::lookupKind("["): {
				evo::Result<evo::SmallVector<AST::Node>> index_inits = this->parse_array_init();
				if(index_inits.isError()){ return Result::Code::ERROR; }

				return this->source.ast_buffer.createArrayInitNew(
					keyword_new, type.value(), std::move(index_inits.value())
				);
			} break;

			case Token::lookupKind("{"): {
				evo::Result<evo::SmallVector<AST::DesignatedInitNew::MemberInit>> member_inits = 
					this->parse_designated_init();
				if(member_inits.isError()){ return Result::Code::ERROR; }

				return this->source.ast_buffer.createDesignatedInitNew(
					keyword_new, type.value(), std::move(member_inits.value())
				);
			} break;
		}

		this->expected_but_got(
			"function call arguments or struct initializer list after type in operator [new]", this->reader.peek()
		);
		return Result::Code::ERROR;
	}



	auto Parser::parse_try_expr() -> Result {
		if(this->assert_token(Token::Kind::KEYWORD_TRY).isError()){ return Result::Code::ERROR; }
			
		const Result attempt_expr = [&]() -> Result {
			switch(this->reader[this->reader.peek()].kind()){
				case Token::Kind::KEYWORD_NEW: return this->parse_new_expr();
				default: return this->parse_term<TermKind::EXPR>();
			}			
		}();

		if(this->check_result(attempt_expr, "attempt expression in try/else expression").isError()){
			return Result::Code::ERROR;
		}

		if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }

		switch(this->reader[this->reader.peek()].kind()){
			case Token::Kind::KEYWORD_ELSE: {
				const Token::ID else_token_id = this->reader.next();

				auto except_params = evo::SmallVector<AST::TryElse::ExceptParam>();

				if(this->reader[this->reader.peek()].kind() == Token::lookupKind("<")){
					if(this->assert_token(Token::lookupKind("<")).isError()){ return Result::Code::ERROR; }

					while(true){
						if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
						if(this->reader[this->reader.peek()].kind() == Token::lookupKind(">")){
							if(this->assert_token(Token::lookupKind(">")).isError()){ return Result::Code::ERROR; }
							break;
						}

						if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
						if(this->reader[this->reader.peek()].kind() == Token::lookupKind("_")){
							except_params.emplace_back(this->reader.next(), std::nullopt);

						}else{
							const Result ident = this->parse_ident();
							if(this->check_result(ident, "identifier in except parameter block").isError()){
								return Result::Code::ERROR;
							}

							if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
							if(this->expect_token(
								Token::lookupKind(":"), "after except parameter identifier"
							).isError()){
								return Result::Code::ERROR;
							}

							const Result type = this->parse_type<TypeKind::EXPLICIT_MAYBE_DEDUCER>();
							if(this->check_result(type, "except parameter type").isError()){
								return Result::Code::ERROR;
							}


							except_params.emplace_back(AST::ASTBuffer::getIdent(ident.value()), type.value());
						}

						// check if ending or should continue
						const Token::Kind after_arg_next_token_kind = this->reader[this->reader.next()].kind();
						if(after_arg_next_token_kind != Token::lookupKind(",")){
							if(after_arg_next_token_kind != Token::lookupKind(">")){
								this->expected_but_got(
									"[,] at end of except parameter or [>] at end of except parameter block",
									this->reader.peek(-1)
								);
								return Result::Code::ERROR;
							}

							break;
						}
					}
				}

				const Result except_block = this->parse_block(BlockLabelRequirement::NOT_ALLOWED);
				if(this->check_result(except_block, "except block in try/else expression").isError()){
					return Result::Code::ERROR;
				}

				return this->source.ast_buffer.createTryElse(
					attempt_expr.value(), except_block.value(), std::move(except_params), else_token_id
				);
			} break;

			case Token::Kind::KEYWORD_CATCH: {
				const Token::ID catch_token_id = this->reader.next();

				auto except_params = evo::SmallVector<AST::TryCatch::ExceptParam>();

				if(this->reader[this->reader.peek()].kind() == Token::lookupKind("<")){
					if(this->assert_token(Token::lookupKind("<")).isError()){ return Result::Code::ERROR; }

					while(true){
						if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
						if(this->reader[this->reader.peek()].kind() == Token::lookupKind(">")){
							if(this->assert_token(Token::lookupKind(">")).isError()){ return Result::Code::ERROR; }
							break;
						}


						if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
						if(this->reader[this->reader.peek()].kind() == Token::lookupKind("_")){
							except_params.emplace_back(this->reader.next());

						}else{
							const Result ident = this->parse_ident();
							if(this->check_result(ident, "identifier in except parameter block").isError()){
								return Result::Code::ERROR;
							}

							if(this->expect_num_left(2).isError()){ return Result::Code::ERROR; }
							if(this->expect_token(
								Token::lookupKind(":"), "after except parameter identifier"
							).isError()){
								return Result::Code::ERROR;
							}

							const Result type = this->parse_type<TypeKind::EXPLICIT_MAYBE_DEDUCER>();
							if(this->check_result(type, "except parameter type").isError()){
								return Result::Code::ERROR;
							}


							except_params.emplace_back(AST::ASTBuffer::getIdent(ident.value()), type.value());
						}

						// check if ending or should continue
						if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
						const Token::Kind after_arg_next_token_kind = this->reader[this->reader.next()].kind();
						if(after_arg_next_token_kind != Token::lookupKind(",")){
							if(after_arg_next_token_kind != Token::lookupKind(">")){
								this->expected_but_got(
									"[,] at end of except parameter or [>] at end of except parameter block",
									this->reader.peek(-1)
								);
								return Result::Code::ERROR;
							}

							break;
						}
					}
				}

				const Result except_expr = this->parse_expr();
				if(this->check_result(except_expr, "except expression in try/catch expression").isError()){
					return Result::Code::ERROR;
				}

				return this->source.ast_buffer.createTryCatch(
					attempt_expr.value(), except_expr.value(), std::move(except_params), catch_token_id
				);
			} break;

			default: {
				this->context.emitError(
					"[try] expressions without [else] or [catch] are currently unsupported",
					Diagnostic::Location::get(attempt_expr.value(), this->source)
				);
				return Result::Code::ERROR;
			} break;
		}
	}



	template<Parser::TermKind TERM_KIND>
	auto Parser::parse_term() -> Result {
		Result output = [&](){
			if constexpr(TERM_KIND == TermKind::EXPLICIT_TYPE || TERM_KIND == TermKind::AS_TYPE){
				const Result ident_res = this->parse_ident();
				if(ident_res.code() != Result::Code::WRONG_TYPE){ return ident_res; }

				const Result intrinsic_res = this->parse_intrinsic();
				if(intrinsic_res.code() != Result::Code::WRONG_TYPE){ return intrinsic_res; }

				return this->parse_type_this();
			}else{
				return this->parse_encapsulated_expr();
			}
		}();
		if(output.code() != Result::Code::SUCCESS){ return output; }

		bool should_continue = true;
		while(should_continue){
			if(this->check_num_left(1) == false){ return output; }

			switch(this->reader[this->reader.peek()].kind()){
				case Token::lookupKind("."): {
					const Token::ID accessor_op_token_id = this->reader.next();	

					Result rhs_result = this->parse_ident();
					if(rhs_result.code() == Result::Code::ERROR){
						return Result::Code::ERROR;

					}else if(rhs_result.code() == Result::Code::WRONG_TYPE){
						rhs_result = this->parse_intrinsic();
						if(this->check_result(rhs_result, "identifier or intrinsic after [.] accessor").isError()){
							return Result::Code::ERROR;
						}
					}

					output = this->source.ast_buffer.createInfix(
						output.value(), accessor_op_token_id, rhs_result.value()
					);
				} break;

				case Token::lookupKind(".*"): {
					if constexpr(TERM_KIND == TermKind::EXPLICIT_TYPE || TERM_KIND == TermKind::AS_TYPE){
						Diagnostic::Info diagnostics_info = [](){
							if constexpr(TERM_KIND == TermKind::AS_TYPE){
								return Diagnostic::Info(
									"Did you mean to put parentheses around the preceding [as] operation?"
								);
							}else{
								return Diagnostic::Info("Did you mean pointer ([*]) instead?");
							}
						}();

						this->context.emitError(
							"A dereference operator ([.*]) should not follow a type",
							Diagnostic::Location::get(this->reader.peek(), this->source),
							evo::SmallVector<Diagnostic::Info>{std::move(diagnostics_info)}
						);
						return Result::Code::ERROR;

					}else if constexpr(
						TERM_KIND == TermKind::TEMPLATE_ARG || TERM_KIND == TermKind::TEMPLATE_ARG_MAYBE_DEDUCER
					){
						return Result::Code::WRONG_TYPE;

					}else{
						output = this->source.ast_buffer.createPostfix(output.value(), this->reader.next());
					}

				} break;

				case Token::lookupKind(".?"): {
					if constexpr(TERM_KIND == TermKind::EXPLICIT_TYPE || TERM_KIND == TermKind::AS_TYPE){
						Diagnostic::Info diagnostics_info = [](){
							if constexpr(TERM_KIND == TermKind::AS_TYPE){
								return Diagnostic::Info(
									"Did you mean to put parentheses around the preceding [as] operation?"
								);
							}else{
								return Diagnostic::Info("Did you mean optional ([?]) instead?");
							}
						}();

						this->context.emitError(
							"An unwrap operator ([.?]) should not follow a type",
							Diagnostic::Location::get(this->reader.peek(), this->source),
							evo::SmallVector<Diagnostic::Info>{diagnostics_info}
						);
						return Result::Code::ERROR;

					}else if constexpr(
						TERM_KIND == TermKind::TEMPLATE_ARG || TERM_KIND == TermKind::TEMPLATE_ARG_MAYBE_DEDUCER
					){
						return Result::Code::WRONG_TYPE;

					}else{
						output = this->source.ast_buffer.createPostfix(output.value(), this->reader.next());
					}
				} break;

				case Token::lookupKind("..."): {
					if constexpr(TERM_KIND == TermKind::EXPR){
						output = this->source.ast_buffer.createPostfix(output.value(), this->reader.next());
						
					}else{
						should_continue = false;
						break;
					}
				} break;

				case Token::lookupKind("<{"): {
					if(this->assert_token(Token::lookupKind("<{")).isError()){ return Result::Code::ERROR; }
					
					auto args = evo::SmallVector<AST::Node>();

					bool is_first_expr = true;

					while(true){
						if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
						if(this->reader[this->reader.peek()].kind() == Token::lookupKind("}>")){
							if(this->assert_token(Token::lookupKind("}>")).isError()){ return Result::Code::ERROR; }
							break;
						}
						
						Result arg = [&](){
							if constexpr(
								TERM_KIND == TermKind::EXPLICIT_TYPE_MAYBE_DEDUCER
								|| TERM_KIND == TermKind::TEMPLATE_ARG_MAYBE_DEDUCER
							){
								return this->parse_type<TypeKind::TEMPLATE_ARG_MAYBE_DEDUCER>();

							}else if constexpr(
								TERM_KIND == TermKind::EXPLICIT_TYPE_MAYBE_ANONYMOUS_DEDUCER
								|| TERM_KIND == TermKind::TEMPLATE_ARG_MAYBE_ANONYMOUS_DEDUCER
							){
								return this->parse_type<TypeKind::TEMPLATE_ARG_MAYBE_ANONYMOUS_DEDUCER>();

							}else{
								return this->parse_type<TypeKind::TEMPLATE_ARG>();
							}
						}();


						if(arg.code() == Result::Code::ERROR){
							return Result::Code::ERROR;

						}else if(arg.code() == Result::Code::WRONG_TYPE){
							arg = this->parse_expr();
							if(this->check_result(arg, "argument inside template pack").isError()){
								return Result::Code::ERROR;
							}
						}

						args.emplace_back(arg.value());

						// check if ending or should continue
						if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
						const Token::Kind after_arg_next_token_kind = this->reader[this->reader.next()].kind();
						if(after_arg_next_token_kind != Token::lookupKind(",")){
							if(after_arg_next_token_kind != Token::lookupKind("}>")){
								this->expected_but_got(
									"[,] at end of template argument or [}>] at end of template argument block",
									this->reader.peek(-1)
								);
								return Result::Code::ERROR;
							}

							is_first_expr = false;
							break;
						}
					}

					output = this->source.ast_buffer.createTemplatedExpr(output.value(), std::move(args));
				} break;


				case Token::lookupKind("("): {
					if constexpr(TERM_KIND == TermKind::EXPLICIT_TYPE || TERM_KIND == TermKind::AS_TYPE){
						if(output.value().kind() == AST::Kind::INTRINSIC){
							evo::Result<evo::SmallVector<AST::FuncCall::Arg>> args = this->parse_func_call_args();
							if(args.isError()){ return Result::Code::ERROR; }

							output = this->source.ast_buffer.createFuncCall(output.value(), std::move(args.value()));
						}else{
							should_continue = false;
							break;
						}

					}else{
						evo::Result<evo::SmallVector<AST::FuncCall::Arg>> args = this->parse_func_call_args();
						if(args.isError()){ return Result::Code::ERROR; }

						output = this->source.ast_buffer.createFuncCall(output.value(), std::move(args.value()));
					}
				} break;

				case Token::lookupKind("["): {
					if constexpr(TERM_KIND == TermKind::EXPR){
						const Token::ID open_bracket = this->reader.next();

						auto indices = evo::SmallVector<AST::Node>();
						while(true){
							if(this->reader[this->reader.peek()].kind() == Token::lookupKind("]")){
								if(this->assert_token(Token::lookupKind("]")).isError()){ return Result::Code::ERROR; }
								break;
							}


							const Result index = this->parse_expr();
							if(this->check_result(index, "index inside indexer").isError()){
								return Result::Code::ERROR;
							}

							indices.emplace_back(index.value());

							// check if ending or should continue
							const Token::Kind after_arg_next_token_kind = this->reader[this->reader.next()].kind();
							if(after_arg_next_token_kind != Token::lookupKind(",")){
								if(after_arg_next_token_kind != Token::lookupKind("]")){
									this->expected_but_got(
										"[,] at end of index or []] at end of indexer block",
										this->reader.peek(-1)
									);
									return Result::Code::ERROR;
								}

								break;
							}
						}

						output =
							this->source.ast_buffer.createIndexer(output.value(), std::move(indices), open_bracket);

					}else{
						should_continue = false;
						break;
					}
				} break;

				default: {
					should_continue = false;
				} break;
			}
		}

		return output;
	}


	auto Parser::parse_term_stmt() -> Result {
		const Result term = this->parse_term<TermKind::EXPR>();
		if(term.code() != Result::Code::SUCCESS){ return term; }

		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		if(this->expect_token(Token::lookupKind(";"), "after term statement").isError()){ return Result::Code::ERROR; }

		return term;
	}


	auto Parser::parse_encapsulated_expr() -> Result {
		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
		switch(this->reader[this->reader.peek()].kind()){
			case Token::lookupKind("("): {
				const Token::ID open_token_id = this->reader.next();
				
				const Result inner_expr = this->parse_sub_expr();
				if(inner_expr.code() != Result::Code::SUCCESS){ return inner_expr; }

				if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
				if(this->reader[this->reader.peek()].kind() != Token::lookupKind(")")){
					this->expected_but_got(
						"either closing [)] around expression or continuation of sub-expression",
						this->reader.peek(),
						evo::SmallVector<Diagnostic::Info>{
							Diagnostic::Info(
								"parenthesis opened here", Diagnostic::Location::get(open_token_id, this->source)
							),
						}
					);

					return Result::Code::ERROR;
				}

				if(this->assert_token(Token::lookupKind(")")).isError()){ return Result::Code::ERROR; }

				return inner_expr;
			} break;

			case Token::lookupKind("{"): {
				return this->parse_block(BlockLabelRequirement::REQUIRED);
			} break;

			case Token::Kind::KEYWORD_UNSAFE: {
				const Token::ID unsafe_token_id = this->reader.next();

				if(this->expect_num_left(3).isError()){ return Result::Code::ERROR; }
				if(this->expect_token(Token::lookupKind("{"), "after [unsafe} in unsafe expression").isError()){
					return Result::Code::ERROR;
				}

				const Result encapsulated_expr = this->parse_sub_expr();
				if(encapsulated_expr.code() != Result::Code::SUCCESS){ return encapsulated_expr; }

				if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
				if(this->expect_token(
					Token::lookupKind("}"), "after encapsulated expression in unsafe expression"
				).isError()){
					return Result::Code::ERROR;
				}

				return this->source.ast_buffer.createUnsafe(unsafe_token_id, encapsulated_expr.value());
			} break;

			default: {
				return this->parse_atom(); // TODO(PERF): inline this and add to the switch (also change name of func)
			} break;
		}
	}

	auto Parser::parse_atom() -> Result {
		Result result = this->parse_asm<false>();
		if(result.code() != Result::Code::WRONG_TYPE){ return result; }

		result = this->parse_ident();
		if(result.code() != Result::Code::WRONG_TYPE){ return result; }

		result = this->parse_literal();
		if(result.code() != Result::Code::WRONG_TYPE){ return result; }

		result = this->parse_intrinsic();
		if(result.code() != Result::Code::WRONG_TYPE){ return result; }

		result = this->parse_this();
		if(result.code() != Result::Code::WRONG_TYPE){ return result; }

		result = this->parse_type_this();
		if(result.code() != Result::Code::WRONG_TYPE){ return result; }

		return Result::Code::WRONG_TYPE;
	}

	auto Parser::parse_attribute_block() -> Result {
		auto attributes = evo::SmallVector<AST::AttributeBlock::Attribute>();

		while(this->reader.at_end() == false && this->reader[this->reader.peek()].kind() == Token::Kind::ATTRIBUTE){
			const Token::ID attr_token_id = this->reader.next();
			auto arguments = evo::StaticVector<AST::Node, 2>();

			if(this->check_num_left(1) && this->reader[this->reader.peek()].kind() == Token::lookupKind("(")){
				if(this->assert_token(Token::lookupKind("(")).isError()){ return Result::Code::ERROR; }

				const Result argument_result = this->parse_expr();
				if(this->check_result(argument_result, "argument in attribute after [(]").isError()){
					return Result::Code::ERROR;
				}
				arguments.emplace_back(argument_result.value());

				if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
				if(this->reader[this->reader.peek()].kind() == Token::lookupKind(",")){
					if(this->assert_token(Token::lookupKind(",")).isError()){ return Result::Code::ERROR; }

					const Result argument2_result = this->parse_expr();
					if(this->check_result(argument2_result, "argument in attribute after [,]").isError()){
						return Result::Code::ERROR;
					}
					arguments.emplace_back(argument2_result.value());
				}

				if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
				if(this->expect_token(Token::lookupKind(")"), "after attribute argument").isError()){
					return Result::Code::ERROR;
				}

			}

			attributes.emplace_back(attr_token_id, std::move(arguments));
		}

		return this->source.ast_buffer.createAttributeBlock(std::move(attributes));
	}


	auto Parser::parse_ident() -> Result {
		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }

		switch(this->reader[this->reader.peek()].kind()){
			case Token::Kind::IDENT: case Token::Kind::ESCAPE_IDENT:{
				return AST::Node(AST::Kind::IDENT, this->reader.next());
			} break;

			default: {
				return Result::Code::WRONG_TYPE;
			} break;
		}
	}

	auto Parser::parse_intrinsic() -> Result {
		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }

		if(this->reader[this->reader.peek()].kind() != Token::Kind::INTRINSIC){
			return Result::Code::WRONG_TYPE;
		}

		return AST::Node(AST::Kind::INTRINSIC, this->reader.next());
	}

	auto Parser::parse_type_this() -> Result {
		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }

		if(this->reader[this->reader.peek()].kind() != Token::Kind::TYPE_THIS){
			return Result::Code::WRONG_TYPE;
		}

		return AST::Node(AST::Kind::TYPE_THIS, this->reader.next());
	}

	auto Parser::parse_literal() -> Result {
		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }

		switch(this->reader[this->reader.peek()].kind()){
			case Token::Kind::LITERAL_BOOL:
			case Token::Kind::LITERAL_INT:
			case Token::Kind::LITERAL_FLOAT:
			case Token::Kind::LITERAL_STRING:
			case Token::Kind::LITERAL_CHAR:
			case Token::Kind::KEYWORD_NULL:
				break;

			default:
				return Result::Code::WRONG_TYPE;
		}

		return AST::Node(AST::Kind::LITERAL, this->reader.next());
	}


	auto Parser::parse_uninit() -> Result {
		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }

		if(this->reader[this->reader.peek()].kind() != Token::Kind::KEYWORD_UNINIT){
			return Result::Code::WRONG_TYPE;
		}

		return AST::Node(AST::Kind::UNINIT, this->reader.next());
	}

	auto Parser::parse_zeroinit() -> Result {
		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }

		if(this->reader[this->reader.peek()].kind() != Token::Kind::KEYWORD_ZEROINIT){
			return Result::Code::WRONG_TYPE;
		}

		return AST::Node(AST::Kind::ZEROINIT, this->reader.next());
	}

	auto Parser::parse_this() -> Result {
		if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }

		if(this->reader[this->reader.peek()].kind() != Token::Kind::KEYWORD_THIS){
			return Result::Code::WRONG_TYPE;
		}

		return AST::Node(AST::Kind::THIS, this->reader.next());
	}



	auto Parser::parse_template_pack() -> Result {
		if(this->reader.at_end() || this->reader[this->reader.peek()].kind() != Token::lookupKind("<{")){
			return Result::Code::WRONG_TYPE;
		}

		auto params = evo::SmallVector<AST::TemplatePack::Param>();

		const Token::ID start_location = this->reader.next();

		bool param_has_default_value = false;
		while(true){
			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("}>")){
				if(this->assert_token(Token::lookupKind("}>")).isError()){ return Result::Code::ERROR; }
				break;
			}

			const Result ident = this->parse_ident();
			if(ident.code() == Result::Code::ERROR){
				return Result::Code::ERROR;
			}else if(ident.code() == Result::Code::WRONG_TYPE){
				this->expected_but_got("identifier in template parameter", this->reader.peek());
				return Result::Code::ERROR;
			}

			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			if(this->expect_token(Token::lookupKind(":"), "after template parameter identifier").isError()){
				return Result::Code::ERROR;
			}
			
			const Result type = this->parse_type<TypeKind::EXPLICIT>();
			if(this->check_result(type, "type in template parameter definition").isError()){
				return Result::Code::ERROR;
			}


			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			auto default_value = std::optional<AST::Node>();
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("=")){
				if(this->assert_token(Token::lookupKind("=")).isError()){ return Result::Code::ERROR; }

				Result default_value_res = this->parse_type<TypeKind::TEMPLATE_ARG>();
				if(default_value_res.code() == Result::Code::ERROR){
					return Result::Code::ERROR;

				}else if(default_value_res.code() == Result::Code::WRONG_TYPE){
					default_value_res = this->parse_expr();
					if(this->check_result(default_value_res, "default value of template parameter").isError()){
						return Result::Code::ERROR;
					}

					default_value = default_value_res.value();

				}else{
					default_value = default_value_res.value();
				}

				param_has_default_value = true;
			}else{
				if(param_has_default_value){
					this->context.emitError(
						"Out of order default value parameter",
						Diagnostic::Location::get(ident.value(), this->source),
						Diagnostic::Info("Parameters without a default value cannot be after one with a default value")
					);
					return Result::Code::ERROR;
				}
			}


			params.emplace_back(AST::ASTBuffer::getIdent(ident.value()), type.value(), default_value);


			// check if ending or should continue
			if(this->expect_num_left(1).isError()){ return Result::Code::ERROR; }
			const Token::Kind after_return_next_token_kind = this->reader[this->reader.next()].kind();
			if(after_return_next_token_kind != Token::lookupKind(",")){
				if(after_return_next_token_kind != Token::lookupKind("}>")){
					this->expected_but_got(
						"[,] at end of template parameter or [}>] at end of template pack",
						this->reader.peek(-1)
					);
					return Result::Code::ERROR;
				}

				break;
			}
		}


		if(params.empty()){
			this->context.emitError(
				"Template parameter blocks cannot be empty",
				Diagnostic::Location::get(start_location, this->source),
				Diagnostic::Info("If you don't want the symbol to be templated, remove the template parameter block")
			);
		}

		return this->source.ast_buffer.createTemplatePack(std::move(params));
	}


	auto Parser::parse_func_params() -> evo::Result<FuncParams> {
		auto params = evo::SmallVector<AST::FuncDef::Param>();
		auto found_variadic_token = std::optional<Token::ID>();

		if(this->expect_num_left(2).isError()){ return evo::resultError; }
		if(this->expect_token(Token::lookupKind("("), "to open parameter block in function definition").isError()){
			return evo::resultError;
		}

		bool param_has_default_value = false;
		while(true){
			if(this->expect_num_left(1).isError()){ return evo::resultError; }
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind(")")){
				if(this->assert_token(Token::lookupKind(")")).isError()){ return evo::resultError; }
				break;
			}

			
			auto param_ident = std::optional<AST::Node>();
			auto param_type = std::optional<AST::Node>();
			using ParamKind = AST::FuncDef::Param::Kind;
			auto param_kind = std::optional<ParamKind>();

			if(this->expect_num_left(2).isError()){ return evo::resultError; }
			if(this->reader[this->reader.peek()].kind() == Token::Kind::KEYWORD_THIS){
				const Token::ID this_token_id = this->reader.next();
				param_ident = AST::Node(AST::Kind::THIS, this_token_id);

			}else{
				const Result param_ident_result = this->parse_ident();
				if(this->check_result(param_ident_result, "identifier or [this] in function parameter").isError()){
					return evo::resultError;
				}
				param_ident = param_ident_result.value();

				if(this->expect_token(Token::lookupKind(":"), "after function parameter identifier").isError()){
					return evo::resultError;
				}

				const Result type = this->parse_type<TypeKind::EXPLICIT_MAYBE_DEDUCER>();
				if(this->check_result(type, "type after [:] in function parameter definition").isError()){
					return evo::resultError;
				}
				param_type = type.value();
			}

			if(this->expect_num_left(1).isError()){ return evo::resultError; }
			if(found_variadic_token.has_value()){
				this->context.emitError(
					"Invalid variadic function parameter",
					Diagnostic::Location::get(*found_variadic_token, this->source),
					evo::SmallVector<Diagnostic::Info>{Diagnostic::Info("Only the last parameter can be variadic")}
				);
				return evo::resultError;
				
			}else if(this->reader[this->reader.peek()].kind() == Token::lookupKind("...")){
				found_variadic_token = this->reader.next();

				if(this->expect_num_left(1).isError()){ return evo::resultError; }
			}


			switch(this->reader[this->reader.peek()].kind()){
				case Token::Kind::KEYWORD_READ: {
					this->reader.skip();
					param_kind = ParamKind::READ;
				} break;

				case Token::Kind::KEYWORD_MUT: {
					this->reader.skip();
					param_kind = ParamKind::MUT;
				} break;

				case Token::Kind::KEYWORD_IN: {
					this->reader.skip();
					param_kind = ParamKind::IN;
				} break;

				default: {
					param_kind = ParamKind::READ;
				} break;
			}

			const Result attributes = this->parse_attribute_block();
			if(attributes.code() == Result::Code::ERROR){ return evo::resultError; }

			if(this->expect_num_left(1).isError()){ return evo::resultError; }
			auto default_value = std::optional<AST::Node>();
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("=")){
				if(this->assert_token(Token::lookupKind("=")).isError()){ return evo::resultError; }

				const Result default_value_res = this->parse_expr();
				if(this->check_result(default_value_res, "function parameter default value").isError()){
					return evo::resultError;
				}

				default_value = default_value_res.value();
				param_has_default_value = true;
			}else{
				if(param_has_default_value){
					this->context.emitError(
						"Out of order default value parameter",
						Diagnostic::Location::get(*param_ident, this->source),
						Diagnostic::Info("Parameters without a default value cannot be after one with a default value")
					);
					return evo::resultError;
				}
			}


			params.emplace_back(*param_ident, param_type, *param_kind, attributes.value(), default_value);

			// check if ending or should continue
			if(this->expect_num_left(1).isError()){ return evo::resultError; }
			const Token::Kind after_param_next_token_kind = this->reader[this->reader.next()].kind();
			if(after_param_next_token_kind != Token::lookupKind(",")){
				if(after_param_next_token_kind != Token::lookupKind(")")){
					this->expected_but_got(
						"[,] at end of function parameter or [)] at end of function parameters block",
						this->reader.peek(-1)
					);
					return evo::resultError;
				}

				break;
			}
		}

		return FuncParams(std::move(params), found_variadic_token.has_value());
	}


	template<bool ALLOW_RETURN_DEDUCERS>
	auto Parser::parse_func_returns() -> evo::Result<evo::SmallVector<AST::FuncDef::Return>> {
		auto returns = evo::SmallVector<AST::FuncDef::Return>();

		static constexpr TypeKind RETURN_TYPE_KIND = ALLOW_RETURN_DEDUCERS
			? TypeKind::EXPLICIT_MAYBE_ANONYMOUS_DEDUCER
			: TypeKind::EXPLICIT;
			

		if(this->expect_num_left(1).isError()){ return evo::resultError; }
		if(this->reader[this->reader.peek()].kind() != Token::lookupKind("(")){
			const Result type = this->parse_type<RETURN_TYPE_KIND>();
			if(this->check_result(type, "Return type in function definition").isError()){ return evo::resultError; }	

			returns.emplace_back(std::nullopt, type.value());

			return returns;
		}


		const Token::ID start_location = this->reader.peek();
		if(this->assert_token(Token::lookupKind("(")).isError()){ return evo::resultError; }

		while(true){
			if(this->expect_num_left(1).isError()){ return evo::resultError; }
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind(")")){
				if(this->assert_token(Token::lookupKind(")")).isError()){ return evo::resultError; }
				break;
			}

			const Result ident = this->parse_ident();
			if(ident.code() == Result::Code::ERROR){
				return evo::resultError;
			}else if(ident.code() == Result::Code::WRONG_TYPE){
				auto infos = evo::SmallVector<Diagnostic::Info>{
					Diagnostic::Info("If a function has multiple return parameters, all must be named"),
				};
				if(returns.empty()){
					infos.emplace_back(
						"If you want a single return value that's unnamed,"
						" remove the parentheses around the return type"
					);
				}

				this->expected_but_got(
					"identifier in function return parameter", this->reader.peek(), std::move(infos)
				);
				return evo::resultError;
			}

			if(this->expect_num_left(3).isError()){ return evo::resultError; }
			if(this->expect_token(Token::lookupKind(":"), "after function return parameter identifier").isError()){
				return evo::resultError;
			}
			
			const Result type = this->parse_type<RETURN_TYPE_KIND>();
			if(this->check_result(type, "type in function return parameter definition").isError()){
				return evo::resultError;
			}

			returns.emplace_back(AST::ASTBuffer::getIdent(ident.value()), type.value());


			// check if ending or should continue
			if(this->expect_num_left(1).isError()){ return evo::resultError; }
			const Token::Kind after_return_next_token_kind = this->reader[this->reader.next()].kind();
			if(after_return_next_token_kind != Token::lookupKind(",")){
				if(after_return_next_token_kind != Token::lookupKind(")")){
					this->expected_but_got(
						"[,] at end of function return parameter or [)] at end of function returns parameters block",
						this->reader.peek(-1)
					);
					return evo::resultError;
				}

				break;
			}
		}


		if(returns.empty()){
			this->context.emitError(
				"Function return blocks must have at least one type",
				Diagnostic::Location::get(start_location, this->source),
				evo::SmallVector<Diagnostic::Info>{
					Diagnostic::Info(
						"For the function to return nothing, replace the return parameter block \"()\" with \"Void\""
					)
				}
			);
			return evo::resultError;
		}


		return returns;
	}


	auto Parser::parse_func_error_returns() -> evo::Result<evo::SmallVector<AST::FuncDef::Return>> {
		auto error_returns = evo::SmallVector<AST::FuncDef::Return>();

		if(this->reader.at_end() || this->reader[this->reader.peek()].kind() != Token::lookupKind("<")){
			return error_returns;
		}

		if(this->assert_token(Token::lookupKind("<")).isError()){ return evo::resultError; }

		if(this->expect_num_left(2).isError()){ return evo::resultError; }
		if(this->reader[this->reader.peek()].kind() == Token::lookupKind(">")){
			this->context.emitError(
				"Error returns parameters cannot be empty",
				Diagnostic::Location::get(this->reader.peek(), this->source),
				evo::SmallVector<Diagnostic::Info>{
					Diagnostic::Info(
						"If you want the function to not have error returns, "
							"the function shouldn't have error return parameter block"
					),
					Diagnostic::Info(
						"If you want the function to have error return but no error return value, "
							"the error return parameter block should only contain [Void]"
					),
				}
			);
			return evo::resultError;
		}




		if(this->reader[this->reader.peek(1)].kind() != Token::lookupKind(":")){
			const Result single_type = this->parse_type<TypeKind::EXPLICIT>();
			if(this->check_result(single_type, "single type in function error return parameter block").isError()){
				return evo::resultError;
			}
			error_returns.emplace_back(std::nullopt, single_type.value());

			if(this->expect_num_left(1).isError()){ return evo::resultError; }
			if(this->expect_token(
				Token::lookupKind(">"), "at end of single type in function error return parameter block"
			).isError()){ return evo::resultError; }

			return error_returns;
		}

		while(true){
			if(this->expect_num_left(1).isError()){ return evo::resultError; }
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind(">")){
				if(this->assert_token(Token::lookupKind(">")).isError()){ return evo::resultError; }
				break;
			}

			const Result ident = this->parse_ident();
			if(this->check_result(ident, "identifier in function error return parameter").isError()){
				return evo::resultError;
			}

			if(this->expect_num_left(2).isError()){ return evo::resultError; }
			if(this->expect_token(
				Token::lookupKind(":"), "after function error return parameter identifier"
			).isError()){
				return evo::resultError;
			}
			
			const Result type = this->parse_type<TypeKind::EXPLICIT>();
			if(this->check_result(type, "type in function error return parameter definition").isError()){
				return evo::resultError;
			}

			error_returns.emplace_back(AST::ASTBuffer::getIdent(ident.value()), type.value());


			// check if ending or should continue
			if(this->expect_num_left(1).isError()){ return evo::resultError; }
			const Token::Kind after_return_next_token_kind = this->reader[this->reader.next()].kind();
			if(after_return_next_token_kind != Token::lookupKind(",")){
				if(after_return_next_token_kind != Token::lookupKind(">")){
					this->expected_but_got(
						"[,] at end of function error return parameter"
							" or [>] at end of function error returns parameters block",
						this->reader.peek(-1)
					);
					return evo::resultError;
				}

				break;
			}
		}

		return error_returns;
	}


	auto Parser::parse_func_call_args() -> evo::Result<evo::SmallVector<AST::FuncCall::Arg>> {
		if(this->expect_num_left(2).isError()){ return evo::resultError; }

		if(this->assert_token(Token::lookupKind("(")).isError()){ return evo::resultError; }
		
		auto args = evo::SmallVector<AST::FuncCall::Arg>();

		while(true){
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind(")")){
				if(this->assert_token(Token::lookupKind(")")).isError()){ return evo::resultError; }
				break;
			}

			auto arg_ident = std::optional<Token::ID>();

			if(this->expect_num_left(3).isError()){ return evo::resultError; }

			if(
				(
					this->reader[this->reader.peek()].kind() == Token::Kind::IDENT
					|| this->reader[this->reader.peek()].kind() == Token::Kind::ESCAPE_IDENT
				)
				&& this->reader[this->reader.peek(1)].kind() == Token::lookupKind(":")
			){
				arg_ident = this->reader.next();
				if(this->assert_token(Token::lookupKind(":")).isError()){ return evo::resultError; }
			}

			const Result expr_result = this->parse_expr();
			if(this->check_result(expr_result, "expression argument inside function call").isError()){
				return evo::resultError;
			}

			args.emplace_back(arg_ident, expr_result.value());

			// check if ending or should continue
			if(this->expect_num_left(1).isError()){ return evo::resultError; }
			const Token::Kind after_arg_next_token_kind = this->reader[this->reader.next()].kind();
			if(after_arg_next_token_kind != Token::lookupKind(",")){
				if(after_arg_next_token_kind != Token::lookupKind(")")){
					this->expected_but_got(
						"[,] at end of function call argument or [)] at end of function call argument block",
						this->reader.peek(-1)
					);
					return evo::resultError;
				}

				break;
			}
		}

		return args;
	}


	auto Parser::parse_array_init() -> evo::Result<evo::SmallVector<AST::Node>> {
		if(this->expect_num_left(2).isError()){ return evo::resultError; }

		if(this->assert_token(Token::lookupKind("[")).isError()){ return evo::resultError; }
		
		auto init_values = evo::SmallVector<AST::Node>();

		while(true){
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("]")){
				if(this->assert_token(Token::lookupKind("]")).isError()){ return evo::resultError; }
				break;
			}

			const Result expr = this->parse_expr();
			if(this->check_result(expr, "expression in array initializer value").isError()){
				return evo::resultError;
			}

			init_values.emplace_back(expr.value());

			// check if ending or should continue
			if(this->expect_num_left(1).isError()){ return evo::resultError; }
			const Token::Kind after_arg_next_token_kind = this->reader[this->reader.next()].kind();
			if(after_arg_next_token_kind != Token::lookupKind(",")){
				if(after_arg_next_token_kind != Token::lookupKind("]")){
					this->expected_but_got(
						"[,] at end of array initializer value or []] at end of array initializer",
						this->reader.peek(-1)
					);
					return evo::resultError;
				}

				break;
			}
		}

		return init_values;
	}


	auto Parser::parse_designated_init() -> evo::Result<evo::SmallVector<AST::DesignatedInitNew::MemberInit>> {
		if(this->expect_num_left(2).isError()){ return evo::resultError; }

		if(this->assert_token(Token::lookupKind("{")).isError()){ return evo::resultError; }
		
		auto init_values = evo::SmallVector<AST::DesignatedInitNew::MemberInit>();

		while(true){
			if(this->reader[this->reader.peek()].kind() == Token::lookupKind("}")){
				if(this->assert_token(Token::lookupKind("}")).isError()){ return evo::resultError; }
				break;
			}


			const Result ident = this->parse_ident();
			if(this->check_result(ident, "identifier in struct initializer value").isError()){
				return evo::resultError;
			}
			
			if(this->expect_num_left(3).isError()){ return evo::resultError; }
			if(this->expect_token(Token::lookupKind("="), "after identifier in struct initializer value").isError()){
				return evo::resultError;
			}

			const Result expr = this->parse_expr();
			if(this->check_result(expr, "expression after [=] in struct initializer value").isError()){
				return evo::resultError;
			}

			init_values.emplace_back(AST::ASTBuffer::getIdent(ident.value()), expr.value());

			// check if ending or should continue
			if(this->expect_num_left(1).isError()){ return evo::resultError; }
			const Token::Kind after_arg_next_token_kind = this->reader[this->reader.next()].kind();
			if(after_arg_next_token_kind != Token::lookupKind(",")){
				if(after_arg_next_token_kind != Token::lookupKind("}")){
					this->expected_but_got(
						"[,] at end of struct initializer value"
						" or [}] at end of struct initializer",
						this->reader.peek(-1)
					);
					return evo::resultError;
				}

				break;
			}
		}

		return init_values;
	}


	




	//////////////////////////////////////////////////////////////////////
	// checking

	auto Parser::expected_but_got(
		std::string_view location_str, Token::ID token_id, evo::SmallVector<Diagnostic::Info>&& infos
	) -> void {
		this->context.emitError(
			std::format("Expected {}, got [{}] instead", location_str, this->reader[token_id].kind()), 
			Diagnostic::Location::get(token_id, this->source),
			std::move(infos)
		);
	}


	auto Parser::check_result(const Result& result, std::string_view location_str) -> evo::Result<> {
		switch(result.code()){
			case Result::Code::SUCCESS: {
				return evo::Result<>();
			} break;

			case Result::Code::WRONG_TYPE: {
				this->expected_but_got(location_str, this->reader.peek());
				return evo::resultError;
			} break;

			case Result::Code::ERROR: {
				return evo::resultError;
			} break;
		}

		evo::debugFatalBreak("Unknown or unsupported result code ({})", evo::to_underlying(result.code()));
	}


	auto Parser::assert_token(Token::Kind kind) -> evo::Result<> {
		#if defined(PCIT_CONFIG_DEBUG)
			const Token::ID next_token_id = this->reader.next();

			if(this->reader[next_token_id].kind() == kind){ return evo::Result<>(); }

			this->context.emitFatal(
				Diagnostic::createFatalMessage(
					std::format("Expected [{}], got [{}] instead", kind, this->reader[next_token_id].kind())
				),
				Diagnostic::Location::get(next_token_id, this->source)
			);

			return evo::resultError;

		#else
			this->reader.skip();
			return evo::Result<>();
		#endif
	}

	auto Parser::expect_token(Token::Kind kind, std::string_view location_str) -> evo::Result<> {
		const Token::ID next_token_id = this->reader.next();
		if(this->reader[next_token_id].kind() == kind){ return evo::Result<>(); }

		this->expected_but_got(std::format("[{}] {}", kind, location_str), next_token_id);
		return evo::resultError;
	}


	auto Parser::expect_num_left(size_t num) -> evo::Result<> {
		if(this->reader.num_left() < num){
			this->unexpected_eof();
			return evo::resultError;
		}

		return evo::Result<>();
	}

	auto Parser::check_num_left(size_t num) -> bool {
		return this->reader.num_left() >= num;
	}

	auto Parser::unexpected_eof() -> void {
		this->context.emitError("Unexpected end of file", Diagnostic::Location::get(this->reader.last(), this->source));
	}


}