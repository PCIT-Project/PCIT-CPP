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

#include "../tokens/Token.hpp"

// forward declaration
namespace pcit::panther::AST{
	class ASTBuffer;
}

namespace pcit::panther::AST{

	enum class Kind : uint32_t {
		NONE, // don't use! only here to allow optimization of std::optional<Node>

		VAR_DEF,
		FUNC_DEF,
		DELETED_SPECIAL_METHOD,
		FUNC_ALIAS_DEF,
		ALIAS_DEF,
		STRUCT_DEF,
		INTERFACE_DEF,
		DELETED_TYPE_DEF,
		INTERFACE_IMPL,
		INTERFACE_MEMBER,
		UNION_DEF,
		ENUM_DEF,

		RETURN,
		ERROR,
		UNREACHABLE,
		CONDITIONAL,
		WHEN_CONDITIONAL,
		WHILE,
		FOR,
		SWITCH,
		WHEN_SWITCH,
		DEFER,
		BREAK,
		CONTINUE,
		DELETE,

		BLOCK,
		FUNC_CALL,
		INDEXER,
		TEMPLATE_PACK,
		TEMPLATED_EXPR,
		
		PREFIX,
		INFIX,
		POSTFIX,

		MULTI_ASSIGN,

		NEW,
		ARRAY_INIT_NEW,
		DESIGNATED_INIT_NEW,

		TRY_ELSE,
		TRY_CATCH,
		UNSAFE,
		ASM,

		ARRAY_TYPE,
		FUNC_TYPE,
		INTERFACE_MAP,
		TYPE,
		TYPEID_CONVERTER,

		ATTRIBUTE_BLOCK,
		ATTRIBUTE,

		DEDUCER,
		PRIMITIVE_TYPE,
		TYPE_THIS,
		IDENT,
		INTRINSIC,
		LITERAL,
		UNINIT,
		ZEROINIT,
		THIS,
		
		DISCARD,
	};


	// access the internal values of this through ASTBuffer
	//    some funcs are static, but if not get the ASTBuffer from the respective Source (gotten through SourceManager)
	class Node{
		public:
			constexpr Node(Kind node_kind, Token::ID token_id) : _kind(node_kind), _value{.token_id = token_id} {}
			constexpr Node(Kind node_kind, uint32_t node_index) : _kind(node_kind), _value{.node_index = node_index} {}

			constexpr Node(const Node& rhs) = default;

			[[nodiscard]] constexpr auto kind() const -> Kind { return this->_kind; }


			auto operator==(const Node& rhs) const -> bool {
				return this->_kind == rhs._kind && this->_value.node_index == rhs._value.node_index;
			}

		
		private:
			Kind _kind;

			union Value{
				evo::byte dummy[1];

				Token::ID token_id;
				uint32_t node_index; // used by ASTBuffer to get the data
			} _value;


			friend ASTBuffer;
			friend struct core::OptionalInterface<Node>;
			friend std::hash<Node>;
	};


	static_assert(sizeof(Node) == 8, "sizeof AST::Node is different than expected");
	static_assert(std::is_trivially_copyable_v<Node>, "AST::Node is not trivially copyable");

}



namespace pcit::core{
	
	template<>
	struct OptionalInterface<panther::AST::Node>{
		static constexpr auto init(panther::AST::Node* node) -> void {
			node->_kind = panther::AST::Kind::NONE;
		}

		static constexpr auto has_value(const panther::AST::Node& node) -> bool {
			return node.kind() != panther::AST::Kind::NONE;
		}
	};

}


namespace std{
	
	template<>
	class optional<pcit::panther::AST::Node> : public pcit::core::Optional<pcit::panther::AST::Node>{
		public:
			using pcit::core::Optional<pcit::panther::AST::Node>::Optional;
			using pcit::core::Optional<pcit::panther::AST::Node>::operator=;
	};

}


namespace pcit::panther::AST{
	
	struct VarDef{
		enum class Kind : uint8_t {
			VAR,
			CONST,
			DEF,
		};

		enum class ValueKind{
			STRUCT_MEMBER,
			VALUE,
			DELETE,
		};

		Kind kind;
		Token::ID ident;
		std::optional<Node> type;
		Node attributeBlock;
		ValueKind valueKind;
		std::optional<Node> value; // if ValueKind::STRUCT_MEMBER, nullopt
		                           // if ValueKind::VALUE, is expr
		                           // if ValueKind::DELETE, is message if it has one
	};

	struct FuncDef{
		struct Param{
			enum class Kind : uint8_t {
				READ,
				MUT,
				IN,
			};

			Node name; // either identifier or `this`
			std::optional<Node> type; // no type given if ident is `this`
			Kind kind;
			Node attributeBlock;
			std::optional<Node> defaultValue;

			[[nodiscard]] auto isThis() const -> bool { return this->type.has_value() == false; }
		};

		struct Return{
			std::optional<Token::ID> ident;
			Node type;
		};

		enum class Kind{
			DEF,
			EXTERN,
			DELETE,
		};

		Token::ID name; // either identifier or operator
		std::optional<Node> templatePack;
		evo::SmallVector<Param> params;
		bool isVariadic;
		Kind kind;
		Node attributeBlock;
		evo::SmallVector<Return> returns;
		evo::SmallVector<Return> errorReturns;
		std::optional<Node> value; // if Kind::DEF, nullopt if is an interface method with no default implementation
		                           // if Kind::EXTERN, always contains language
		                           // if Kind::DELETED, delete message (if one was provided)
	};

	struct DeletedSpecialMethod{
		Token::ID memberToken;
		std::optional<Node> message;
	};

	struct FuncAliasDef{
		Token::ID ident;
		Node attributeBlock;
		Node func;
	};


	struct AliasDef{
		Token::ID ident;
		std::optional<Node> templatePack;
		Node attributeBlock;
		Node type;
	};


	struct StructDef{
		Token::ID ident;
		std::optional<Node> templatePack;
		Node attributeBlock;
		Node block;
	};

	struct UnionDef{
		struct Field{
			Token::ID ident;
			Node type;
		};

		Token::ID ident;
		Node attributeBlock;
		evo::SmallVector<Field> fields;
		evo::SmallVector<Node> statements;
	};

	struct EnumDef{
		struct Enumerator{
			Token::ID ident;
			std::optional<Node> value;
		};

		Token::ID ident;
		std::optional<Node> underlyingType;
		Node attributeBlock;
		evo::SmallVector<Enumerator> enumerators;
		evo::SmallVector<Node> statements;
	};


	struct InterfaceDef{
		Token::ID ident;
		Node attributeBlock;
		evo::SmallVector<Node> methods; // Nodes are all FuncDef
		evo::SmallVector<Node> impls; // Nodes are all InterfaceImpl
	};

	struct DeletedTypeDef{
		Token::ID ident;
		std::optional<Node> message;
	};


	struct InterfaceImpl{
		struct Method{
			Token::ID method;
			evo::Variant<Token::ID, Node> value;
		};

		Node target;
		Node attributeBlock;
		evo::SmallVector<Method> methods;
	};

	struct InterfaceMember{
		 Token::ID ident;
		 Node interface;
	};


	struct Return{
		Token::ID keyword;
		std::optional<Node> label;
		evo::Variant<std::monostate, Node, Token::ID> value; // std::monostate == return; Token::ID == return...;
	};

	struct Error{
		Token::ID keyword;
		evo::Variant<std::monostate, Node, Token::ID> value; // std::monostate == error; Token::ID == error...;
	};

	struct Unreachable{
		Token::ID keyword;
		std::optional<Node> message;
	};

	struct Break{
		Token::ID keyword;
		std::optional<Token::ID> label;
	};

	struct Continue{
		Token::ID keyword;
		std::optional<Token::ID> label;
	};

	struct Delete{
		Token::ID keyword;
		Node value;
	};

	struct Conditional{
		Token::ID ifToken;
		std::optional<Token::ID> elseToken;
		Token::ID closeBraceToken;
		Node cond;
		std::optional<Token::ID> optionalUnwrapIdent;
		Node thenBlock;
		std::optional<Node> elseBlock; // either `Block` or `Conditional`
	};

	struct WhenConditional{
		Token::ID keyword;
		Node cond;
		Node attributeBlock;
		Node thenBlock;
		std::optional<Node> elseBlock; // either `Block` or `WhenConditional`
	};

	struct While{
		Token::ID keyword;
		Node cond;
		Node block;
	};

	struct For{
		struct Param{
			Token::ID ident;
			Node type;
			bool isMut; // is false if param is index

			Param(Token::ID _ident, Node _type) : ident(_ident), type(_type), isMut() {}; // for indexers
			Param(Token::ID _ident, Node _type, bool is_mut) : ident(_ident), type(_type), isMut(is_mut) {};
		};

		Token::ID keyword;
		evo::SmallVector<Node> iterables;
		evo::SmallVector<Param> values;
		Node attributeBlock;
		Node block;
		std::optional<Node> elseBlock;
	};

	struct Switch{
		struct Case{
			Token::ID token;
			evo::SmallVector<Node> values; // empty if `else`
			Node block;

			[[nodiscard]] auto isElse() const -> bool { return this->values.empty(); }
		};

		Token::ID keyword;
		Token::ID closeBrace;
		Node cond;
		Node attributeBlock;
		evo::SmallVector<Case> cases;
	};

	struct WhenSwitch{
		struct Case{
			Token::ID token;
			evo::SmallVector<Node> values; // empty if `else`
			Node block;
		};

		Token::ID keyword;
		Token::ID closeBrace;
		Node cond;
		Node attributeBlock;
		evo::SmallVector<Case> cases;
	};

	struct Defer{
		Token::ID keyword;
		Node block;
	};

	struct Block{
		struct Output{
			std::optional<Token::ID> ident;
			Node typeID;
		};

		Token::ID openBrace;
		Token::ID closeBrace;
		std::optional<Token::ID> label;
		evo::SmallVector<Output> outputs; // only used if `.label` has value
		evo::SmallVector<Node> statements;
	};

	struct FuncCall{
		struct Arg{
			std::optional<Token::ID> label;
			Node value;
		};

		Node target;
		evo::SmallVector<Arg> args;
	};

	struct Indexer{
		Node target;
		evo::SmallVector<Node> indices;
		Token::ID openBracket;
	};

	struct TemplatePack{
		struct Param{
			Token::ID ident;
			Node type;
			std::optional<Node> defaultValue;
		};

		evo::SmallVector<Param> params;
	};

	struct TemplatedExpr{
		Node base;
		evo::SmallVector<Node> args;
	};

	struct Prefix{
		Token::ID opTokenID;
		Node rhs;
	};

	struct Infix{
		Node lhs;
		Token::ID opTokenID;
		Node rhs;
	};

	struct Postfix{
		Node lhs;
		Token::ID opTokenID;
	};

	struct MultiAssign{
		Token::ID openBracketLocation;
		evo::SmallVector<Node> assigns;
		Node value;
	};

	struct New{
		Token::ID keyword;
		Node type;
		evo::SmallVector<FuncCall::Arg> args;
	};

	struct ArrayInitNew{
		Token::ID keyword;
		Node type;
		evo::SmallVector<Node> values;
	};

	struct DesignatedInitNew{
		struct MemberInit{
			Token::ID ident;
			Node expr;
		};

		Token::ID keyword;
		Node type;
		evo::SmallVector<MemberInit> memberInits;
	};

	struct TryElse{
		struct ExceptParam{
			Token::ID identTokenID;
			std::optional<Node> type; // nullopt if identTokenID is `_`
		};

		Node attemptExpr;
		Node exceptBlock;
		evo::SmallVector<ExceptParam> exceptParams;
		Token::ID elseTokenID;
	};

	struct TryCatch{
		using ExceptParam = TryElse::ExceptParam;

		Node attemptExpr;
		Node exceptExpr;
		evo::SmallVector<ExceptParam> exceptParams;
		Token::ID catchTokenID;
	};

	struct Unsafe{
		Token::ID keyword;
		Node encapsulated; // block if stmt, expr if expr
	};


	struct Asm{
		struct Param{
			enum class Kind{
				READ,
				MUT,
				IN,
			};

			Token::ID ident;
			Token::ID constraint;
			Node type;
			Node arg;
			Kind kind;
		};

		struct RetParam{
			Token::ID ident;
			Token::ID constraint;
			Node type;
		};

		Token::ID startToken;
		Token::ID asmStr;
		evo::SmallVector<Param> params;
		Node attributeBlock;
		evo::SmallVector<RetParam> retParams; // empty if `Void`
	};


	struct ArrayType{
		Token::ID openBracket;
		Node elemType;
		evo::SmallVector<std::optional<Node>> dimensions; // element is nullopt if dimension is ptr
		std::optional<Node> terminator;
		std::optional<bool> refIsMut; // only has value if is array ref
	};

	struct FuncType{
		struct Param{
			enum class Kind : uint8_t {
				READ,
				MUT,
				IN,
			};
			
			Node type; // no type given if ident is `this`
			Kind kind;
		};

		Token::ID funcKeyword;
		evo::SmallVector<Param> params;
		Node attributeBlock;
		evo::SmallVector<Node> returnTypes;
		evo::SmallVector<Node> errorTypes;
		bool hasNamedReturns;
	};

	struct InterfaceMap{
		struct Polymorphic{ bool isMut; };
		struct Ptr{ Node underlyingType; bool isMut; };

		evo::Variant<Polymorphic, Ptr, Node> underlyingType;
		Token::ID colonToken;
		Node interface;
	};


	struct Type{
		struct Qualifier{
			bool isPtr: 1;
			bool isMut: 1;
			bool isUninit: 1;
			bool isOptional: 1;

			Qualifier(bool is_ptr, bool is_mut, bool is_uninit, bool is_optional)
				: isPtr(is_ptr), isMut(is_mut), isUninit(is_uninit), isOptional(is_optional) {
				evo::debugAssert(is_ptr || is_optional, "must be pointer or optional");
				evo::debugAssert(is_mut == false || is_ptr, "mut must be a pointer");
				evo::debugAssert(is_uninit == false || is_ptr, "uninit must be a pointer");
			}

			[[nodiscard]] auto operator==(const Qualifier& rhs) const -> bool {
				return (std::bit_cast<uint8_t>(*this) & 0b1111) == (std::bit_cast<uint8_t>(rhs) & 0b1111);
			}
		};
		static_assert(sizeof(Qualifier) == 1, "sizeof(AST::Type::Qualifier) != 1");

		Node base;
		evo::SmallVector<Qualifier> qualifiers;
	};

	struct TypeIDConverter{ // example: type(@getTypeID<{Int}>())
		Token::ID keyword;
		Node expr;
	};


	struct AttributeBlock{
		struct Attribute{
			Token::ID attribute;
			evo::StaticVector<Node, 2> args;
		};

		evo::SmallVector<Attribute> attributes;
	};

}



namespace std{
	
	template<>
	struct hash<pcit::panther::AST::Node>{
		auto operator()(const pcit::panther::AST::Node& node) const -> size_t {
			return evo::hashCombine(
				std::hash<uint32_t>{}(evo::to_underlying(node.kind())), std::hash<uint32_t>{}(node._value.node_index)
			);
		}
	};

}
