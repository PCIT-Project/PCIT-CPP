////////////////////////////////////////////////////////////////////////////////////
//                                                                                //
// Part of PCIT-CPP, under the Apache License v2.0 with LLVM and PCIT exceptions. //
// You may not use this file except in compliance with the License.               //
// See `https://github.com/PCIT-Project/PCIT-CPP/blob/main/LICENSE`for info.      //
//                                                                                //
////////////////////////////////////////////////////////////////////////////////////


#include "../include/TypeManager.hpp"

#include <ranges>

#if defined(EVO_COMPILER_MSVC)
	#pragma warning(default : 4062)
#endif

#include "../include/source/SourceManager.hpp"
#include "../include/Context.hpp"
#include "../include/sema/SemaBuffer.hpp"


namespace pcit::panther{

	//////////////////////////////////////////////////////////////////////
	// base type

	auto BaseType::Function::isImplicitRVO(const TypeManager& type_manager) const -> bool {
		if(this->attributes.abi == ABI::C){ return false; }
		if(this->returnsVoid()){ return false; }
		if(this->hasNamedReturns){ return false; }

		const TypeInfo::ID ret_type_id = this->returnTypes[0].asTypeID();

		return type_manager.isTriviallySized(ret_type_id) == false
			|| type_manager.isTriviallyCopyable(ret_type_id) == false
			|| type_manager.isTriviallyMovable(ret_type_id) == false;
	}



	auto BaseType::Alias::getName(const SourceManager& source_manager) const -> std::string_view {
		if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[this->name.as<Token::ID>()].getString();

		}else if(this->isCFamilyType()){
			const CFamilySource& c_family_source = source_manager[this->sourceID.as<CFamilySource::ID>()];
			return c_family_source.getDeclInfo(this->name.as<CFamilySource::DeclInfoID>()).name;

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(this->name.as<BuiltinModule::StringID>());
		}
	}
	auto BaseType::Alias::getPrintName(const SourceManager& source_manager) const -> std::string_view {
		if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[this->name.as<Token::ID>()].getPrintName();

		}else if(this->isCFamilyType()){
			const CFamilySource& c_family_source = source_manager[this->sourceID.as<CFamilySource::ID>()];
			return c_family_source.getDeclInfo(this->name.as<CFamilySource::DeclInfoID>()).name;

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(this->name.as<BuiltinModule::StringID>());
		}
	}


	auto BaseType::DistinctAlias::getName(const SourceManager& source_manager) const -> std::string_view {
		if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[this->name.as<Token::ID>()].getString();

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(this->name.as<BuiltinModule::StringID>());
		}
	}
	auto BaseType::DistinctAlias::getPrintName(const SourceManager& source_manager) const -> std::string_view {
		if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[this->name.as<Token::ID>()].getPrintName();

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(this->name.as<BuiltinModule::StringID>());
		}
	}


	auto BaseType::AliasTemplate::getName(const SourceManager& source_manager) const -> std::string_view {
		const Source& source = source_manager[this->sourceID];
		return source.getTokenBuffer()[this->name].getString();
	}
	auto BaseType::AliasTemplate::getPrintName(const SourceManager& source_manager) const -> std::string_view {
		const Source& source = source_manager[this->sourceID];
		return source.getTokenBuffer()[this->name].getPrintName();
	}

	auto BaseType::AliasTemplate::createOrLookupInstantiation(evo::SmallVector<Arg>&& args) -> InstantiationInfo {
		evo::debugAssert(args.empty() == false, "Cannot have empty args");

		const auto lock = std::scoped_lock(this->instantiation_lock);

		auto find = this->instantiation_map.find(args);
		if(find == this->instantiation_map.end()){
			const uint32_t instantiation_id = uint32_t(this->instantiations.size());
			Instantiation& new_instantiation = this->instantiations[this->instantiations.emplace_back()];
			this->instantiation_map.emplace(std::move(args), new_instantiation);
			return InstantiationInfo(new_instantiation, instantiation_id);

		}else{
			return InstantiationInfo(find->second, std::nullopt);
		}
	}

	auto BaseType::AliasTemplate::getInstantiationArgs(uint32_t instantiation_id) const -> evo::SmallVector<Arg> {
		const auto lock = std::scoped_lock(this->instantiation_lock);

		const Instantiation* instantiation_ptr = &this->instantiations[instantiation_id];

		for(const auto& instantiation_map_item : this->instantiation_map){
			if(&instantiation_map_item.second == instantiation_ptr){
				return instantiation_map_item.first;
			}
		}

		evo::debugFatalBreak("Didn't find instantiation: {}", instantiation_id);
	}



	auto BaseType::Struct::getName(const SourceManager& source_manager) const -> std::string_view {
		if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[this->name.as<Token::ID>()].getString();

		}else if(this->isCFamilyType()){
			const CFamilySource& c_family_source = source_manager[this->sourceID.as<CFamilySource::ID>()];
			return c_family_source.getDeclInfo(this->name.as<CFamilySource::DeclInfoID>()).name;

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(this->name.as<BuiltinModule::StringID>());
		}
	}
	auto BaseType::Struct::getPrintName(const SourceManager& source_manager) const -> std::string_view {
		if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[this->name.as<Token::ID>()].getPrintName();

		}else if(this->isCFamilyType()){
			const CFamilySource& c_family_source = source_manager[this->sourceID.as<CFamilySource::ID>()];
			return c_family_source.getDeclInfo(this->name.as<CFamilySource::DeclInfoID>()).name;

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(this->name.as<BuiltinModule::StringID>());
		}
	}


	auto BaseType::Struct::getMemberName(const MemberVar& member, const SourceManager& source_manager) const
	-> std::string_view {
		if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[member.name.as<Token::ID>()].getString();

		}else if(this->isCFamilyType()){
			const CFamilySource& c_family_source = source_manager[this->sourceID.as<CFamilySource::ID>()];
			return c_family_source.getDeclInfo(member.name.as<CFamilySource::DeclInfoID>()).name;

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(member.name.as<BuiltinModule::StringID>());
		}
	}
	auto BaseType::Struct::getMemberPrintName(const MemberVar& member, const SourceManager& source_manager) const
	-> std::string_view {
		if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[member.name.as<Token::ID>()].getPrintName();

		}else if(this->isCFamilyType()){
			const CFamilySource& c_family_source = source_manager[this->sourceID.as<CFamilySource::ID>()];
			return c_family_source.getDeclInfo(member.name.as<CFamilySource::DeclInfoID>()).name;

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(member.name.as<BuiltinModule::StringID>());
		}
	}



	auto BaseType::StructTemplate::getName(const SourceManager& source_manager) const -> std::string_view {
		const Source& source = source_manager[this->sourceID];
		return source.getTokenBuffer()[this->identTokenID].getString();
	}
	auto BaseType::StructTemplate::getPrintName(const SourceManager& source_manager) const -> std::string_view {
		const Source& source = source_manager[this->sourceID];
		return source.getTokenBuffer()[this->identTokenID].getPrintName();
	}

	auto BaseType::StructTemplate::createOrLookupInstantiation(evo::SmallVector<Arg>&& args) -> InstantiationInfo {
		evo::debugAssert(args.empty() == false, "Cannot have empty args");

		const auto lock = std::scoped_lock(this->instantiation_lock);

		auto find = this->instantiation_map.find(args);
		if(find == this->instantiation_map.end()){
			const uint32_t instantiation_id = uint32_t(this->instantiations.size());
			Instantiation& new_instantiation = this->instantiations[this->instantiations.emplace_back()];
			this->instantiation_map.emplace(std::move(args), new_instantiation);
			return InstantiationInfo(new_instantiation, instantiation_id);

		}else{
			return InstantiationInfo(find->second, std::nullopt);
		}
	}

	auto BaseType::StructTemplate::getInstantiationArgs(uint32_t instantiation_id) const -> evo::SmallVector<Arg> {
		const auto lock = std::scoped_lock(this->instantiation_lock);

		const Instantiation* instantiation_ptr = &this->instantiations[instantiation_id];

		for(const auto& instantiation_map_item : this->instantiation_map){
			if(&instantiation_map_item.second == instantiation_ptr){
				return instantiation_map_item.first;
			}
		}

		evo::debugFatalBreak("Didn't find instantiation: {}", instantiation_id);
	}



	auto BaseType::Union::getName(const SourceManager& source_manager) const -> std::string_view {
		if(this->isCFamilyType()){
			const CFamilySource& c_family_source = source_manager[this->sourceID.as<CFamilySource::ID>()];
			return c_family_source.getDeclInfo(this->name.as<CFamilySource::DeclInfoID>()).name;

		}else if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[this->name.as<Token::ID>()].getString();

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(this->name.as<BuiltinModule::StringID>());
		}
	}
	auto BaseType::Union::getPrintName(const SourceManager& source_manager) const -> std::string_view {
		if(this->isCFamilyType()){
			const CFamilySource& c_family_source = source_manager[this->sourceID.as<CFamilySource::ID>()];
			return c_family_source.getDeclInfo(this->name.as<CFamilySource::DeclInfoID>()).name;

		}else if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[this->name.as<Token::ID>()].getPrintName();

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(this->name.as<BuiltinModule::StringID>());
		}
	}


	auto BaseType::Union::getFieldName(const Field& field, const SourceManager& source_manager) const
	-> std::string_view {
		if(this->isCFamilyType()){
			const CFamilySource& c_family_source = source_manager[this->sourceID.as<CFamilySource::ID>()];
			return c_family_source.getDeclInfo(field.name.as<CFamilySource::DeclInfoID>()).name;

		}else if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[field.name.as<Token::ID>()].getString();

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(field.name.as<BuiltinModule::StringID>());
		}
	}
	auto BaseType::Union::getFieldPrintName(const Field& field, const SourceManager& source_manager) const
	-> std::string_view {
		if(this->isCFamilyType()){
			const CFamilySource& c_family_source = source_manager[this->sourceID.as<CFamilySource::ID>()];
			return c_family_source.getDeclInfo(field.name.as<CFamilySource::DeclInfoID>()).name;

		}else if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[field.name.as<Token::ID>()].getPrintName();

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(field.name.as<BuiltinModule::StringID>());
		}
	}



	auto BaseType::Enum::getName(const SourceManager& source_manager) const -> std::string_view {
		if(this->isCFamilyType()){
			const CFamilySource& c_family_source = source_manager[this->sourceID.as<CFamilySource::ID>()];
			return c_family_source.getDeclInfo(this->name.as<CFamilySource::DeclInfoID>()).name;

		}else if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[this->name.as<Token::ID>()].getString();

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(this->name.as<BuiltinModule::StringID>());
		}
	}
	auto BaseType::Enum::getPrintName(const SourceManager& source_manager) const -> std::string_view {
		if(this->isCFamilyType()){
			const CFamilySource& c_family_source = source_manager[this->sourceID.as<CFamilySource::ID>()];
			return c_family_source.getDeclInfo(this->name.as<CFamilySource::DeclInfoID>()).name;

		}else if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[this->name.as<Token::ID>()].getPrintName();

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(this->name.as<BuiltinModule::StringID>());
		}
	}


	auto BaseType::Enum::getEnumeratorName(const Enumerator& enumerator, const SourceManager& source_manager) const
	-> std::string_view {
		if(this->isCFamilyType()){
			const CFamilySource& c_family_source = source_manager[this->sourceID.as<CFamilySource::ID>()];
			return c_family_source.getDeclInfo(enumerator.name.as<CFamilySource::DeclInfoID>()).name;

		}else if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[enumerator.name.as<Token::ID>()].getString();

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(enumerator.name.as<BuiltinModule::StringID>());
		}
	}
	auto BaseType::Enum::getEnumeratorPrintName(const Enumerator& enumerator, const SourceManager& source_manager) const
	-> std::string_view {
		if(this->isCFamilyType()){
			const CFamilySource& c_family_source = source_manager[this->sourceID.as<CFamilySource::ID>()];
			return c_family_source.getDeclInfo(enumerator.name.as<CFamilySource::DeclInfoID>()).name;

		}else if(this->isPTHRSourceType()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[enumerator.name.as<Token::ID>()].getPrintName();

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(enumerator.name.as<BuiltinModule::StringID>());
		}
	}


	auto BaseType::Interface::getName(const SourceManager& source_manager) const -> std::string_view {
		if(this->sourceID.is<SourceID>()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[this->name.as<Token::ID>()].getString();

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(this->name.as<BuiltinModule::StringID>());
		}
	}
	auto BaseType::Interface::getPrintName(const SourceManager& source_manager) const -> std::string_view {
		if(this->sourceID.is<SourceID>()){
			const Source& source = source_manager[this->sourceID.as<Source::ID>()];
			return source.getTokenBuffer()[this->name.as<Token::ID>()].getPrintName();

		}else{
			const BuiltinModule& builtin_module = source_manager[this->sourceID.as<BuiltinModule::ID>()];
			return builtin_module.getString(this->name.as<BuiltinModule::StringID>());
		}
	}


	auto BaseType::Interface::getInterfaceMemberName(
		const InterfaceMember& interface_member, const class panther::SourceManager& source_manager
	) const -> std::string_view {
		const Source& source = source_manager[this->sourceID.as<Source::ID>()];
		return source.getTokenBuffer()[interface_member.ident].getString();
	}
	auto BaseType::Interface::getInterfaceMemberPrintName(
		const InterfaceMember& interface_member, const class panther::SourceManager& source_manager
	) const -> std::string_view {
		const Source& source = source_manager[this->sourceID.as<Source::ID>()];
		return source.getTokenBuffer()[interface_member.ident].getPrintName();
	}


	auto BaseType::Interface::isInlineVTable([[maybe_unused]] const class TypeManager& type_manager) const -> bool {
		evo::debugAssert(this->isPolymorphic, "Must be polymorphic to have a vtable");

		const Interface* target_interface = this;

		while(true){
			if(target_interface->methodsAndMembers.size() > 1){ return false; }
			if(target_interface->methodsAndMembers.size() == 0){ return true; }
			if(target_interface->methodsAndMembers[0].is<sema::FuncID>()){ return true; }

			// TODO(FUTURE): make single member with single method, inline
			//               (also then remove [[maybe_unused]])
			return false;

			// target_interface = &type_manager.getInterface(
			// 	target_interface->methodsAndMembers[0].as<InterfaceMember>().interfaceID
			// );
		}
	}





	//////////////////////////////////////////////////////////////////////
	// type manager


	auto TypeManager::initPrimitives() -> void {
		evo::debugAssert(this->primitivesInitialized() == false, "primitives already initialized");

		this->primitives.emplace_back(Token::Kind::TYPE_INT);
		const BaseType::Primitive::ID type_isize   = this->primitives.emplace_back(Token::Kind::TYPE_ISIZE);
		this->primitives.emplace_back(Token::Kind::TYPE_UINT);
		const BaseType::Primitive::ID type_usize   = this->primitives.emplace_back(Token::Kind::TYPE_USIZE);
		const BaseType::Primitive::ID type_f16     = this->primitives.emplace_back(Token::Kind::TYPE_F16);
		const BaseType::Primitive::ID type_f32     = this->primitives.emplace_back(Token::Kind::TYPE_F32);
		const BaseType::Primitive::ID type_f64     = this->primitives.emplace_back(Token::Kind::TYPE_F64);
		const BaseType::Primitive::ID type_f80     = this->primitives.emplace_back(Token::Kind::TYPE_F80);
		const BaseType::Primitive::ID type_f128    = this->primitives.emplace_back(Token::Kind::TYPE_F128);
		const BaseType::Primitive::ID type_byte    = this->primitives.emplace_back(Token::Kind::TYPE_BYTE);
		const BaseType::Primitive::ID type_bool    = this->primitives.emplace_back(Token::Kind::TYPE_BOOL);
		const BaseType::Primitive::ID type_bool32  = this->primitives.emplace_back(Token::Kind::TYPE_BOOL32);
		const BaseType::Primitive::ID type_char    = this->primitives.emplace_back(Token::Kind::TYPE_CHAR);
		const BaseType::Primitive::ID type_raw_ptr = this->primitives.emplace_back(Token::Kind::TYPE_RAWPTR);
		const BaseType::Primitive::ID type_type_id = this->primitives.emplace_back(Token::Kind::TYPE_TYPEID);

		this->primitives.emplace_back(Token::Kind::TYPE_C_WCHAR);
		this->primitives.emplace_back(Token::Kind::TYPE_C_SHORT);
		this->primitives.emplace_back(Token::Kind::TYPE_C_USHORT);
		this->primitives.emplace_back(Token::Kind::TYPE_C_INT);
		this->primitives.emplace_back(Token::Kind::TYPE_C_UINT);
		this->primitives.emplace_back(Token::Kind::TYPE_C_LONG);
		this->primitives.emplace_back(Token::Kind::TYPE_C_ULONG);
		this->primitives.emplace_back(Token::Kind::TYPE_C_LONG_LONG);
		this->primitives.emplace_back(Token::Kind::TYPE_C_ULONG_LONG);
		this->primitives.emplace_back(Token::Kind::TYPE_C_LONG_DOUBLE);

		const BaseType::Primitive::ID type_i8  = this->primitives.emplace_back(Token::Kind::TYPE_I_N, 8);
		const BaseType::Primitive::ID type_i16 = this->primitives.emplace_back(Token::Kind::TYPE_I_N, 16);
		const BaseType::Primitive::ID type_i32 = this->primitives.emplace_back(Token::Kind::TYPE_I_N, 32);
		const BaseType::Primitive::ID type_i64 = this->primitives.emplace_back(Token::Kind::TYPE_I_N, 64);

		const BaseType::Primitive::ID type_ui1  = this->primitives.emplace_back(Token::Kind::TYPE_UI_N, 1);

		const BaseType::Primitive::ID type_ui8  = this->primitives.emplace_back(Token::Kind::TYPE_UI_N, 8);
		const BaseType::Primitive::ID type_ui16 = this->primitives.emplace_back(Token::Kind::TYPE_UI_N, 16);
		const BaseType::Primitive::ID type_ui32 = this->primitives.emplace_back(Token::Kind::TYPE_UI_N, 32);
		const BaseType::Primitive::ID type_ui64 = this->primitives.emplace_back(Token::Kind::TYPE_UI_N, 64);

		const BaseType::Primitive::ID type_i256 = this->primitives.emplace_back(Token::Kind::TYPE_I_N, 256);


		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_bool.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_bool32.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_char.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_ui1.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_ui8.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_ui16.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_ui32.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_ui64.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_i8.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_i16.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_i32.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_i64.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_i256.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_usize.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_isize.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_type_id.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_raw_ptr.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_f16.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_f32.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_f64.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_f80.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_f128.get())));
		this->types.emplace_back(TypeInfo(BaseType::ID(BaseType::Kind::PRIMITIVE, type_byte.get())));

		this->types.emplace_back(
			TypeInfo(
				this->getOrCreateArrayRef(
					BaseType::ArrayRef(
						TypeManager::getTypeChar(),
						evo::SmallVector<BaseType::ArrayRef::Dimension>{BaseType::ArrayRef::Dimension::ptr()},
						std::nullopt,
						false
					)
				)
			)
		);
	}

	auto TypeManager::primitivesInitialized() const -> bool {
		const auto lock = std::scoped_lock(this->primitives_lock);
		return !this->primitives.empty();
	}


	//////////////////////////////////////////////////////////////////////
	// type

	auto TypeManager::getTypeInfo(TypeInfo::ID id) const -> const TypeInfo& {
		const auto lock = std::scoped_lock(this->types_lock);
		evo::debugAssert(id.get() != std::numeric_limits<uint32_t>::max(), "Attempted to lookup the Void TypeInfo");
		evo::debugAssert(
			id.isTemplateDeclInstantiation() == false, "Attempted to lookup the TemplateDeclInstantiation TypeInfo"
		);
		return this->types[id];
	}

	auto TypeManager::getOrCreateTypeInfo(TypeInfo&& lookup_type_info) -> TypeInfo::ID {
		#if defined(PCIT_CONFIG_DEBUG)
			lookup_type_info.qualifiers_debug_verify();
		#endif

		const auto lock = std::scoped_lock(this->types_lock);

		for(uint32_t i = 0; i < this->types.size(); i+=1){
			if(this->types[TypeInfo::ID(i)] == lookup_type_info){
				return TypeInfo::ID(i);
			}
		}

		return this->types.emplace_back(std::move(lookup_type_info));
	}


	auto TypeManager::printType(TypeInfo::VoidableID type_info_id, const Context& context) const 
	-> std::string {
		if(type_info_id.isVoid()) [[unlikely]] {
			return "Void";
		}else{
			return this->printType(type_info_id.asTypeID(), context);
		}
	}

	auto TypeManager::printType(TypeInfo::ID type_info_id, const Context& context) const -> std::string {
		if(type_info_id.isTemplateDeclInstantiation()) [[unlikely]] {
			return "{TEMPLATE DECL INSTANTIATION}";
		}

		const TypeInfo& type_info = this->getTypeInfo(type_info_id);

		std::string type_str = this->printType(type_info.baseTypeID(), context);

		for(const TypeInfo::Qualifier& qualifier : type_info.qualifiers()){
			if(qualifier.isPtr){ type_str += '*'; }
			if(qualifier.isMut){ type_str += "mut"; }
			if(qualifier.isUninit){ type_str += "uninit"; }
			if(qualifier.isOptional){ type_str += '?'; }
		}

		return type_str;
	}


	auto TypeManager::printType(BaseType::ID base_type_id, const Context& context) const -> std::string {
		switch(base_type_id.kind()){
			case BaseType::Kind::DUMMY: evo::debugFatalBreak("Dummy type should not be used");

			case BaseType::Kind::PRIMITIVE: {
				const BaseType::Primitive::ID primitive_id = base_type_id.primitiveID();
				const BaseType::Primitive& primitive = this->getPrimitive(primitive_id);

				if(primitive.kind() == Token::Kind::TYPE_I_N){
					return std::format("I{}", primitive.bitWidth());

				}else if(primitive.kind() == Token::Kind::TYPE_UI_N){
					return std::format("UI{}", primitive.bitWidth());

				}else{
					return std::string(Token::printKind(primitive.kind()));
				}
			} break;

			case BaseType::Kind::FUNCTION: {
				const BaseType::Function& func_type = this->getFunction(base_type_id.funcID());

				std::string output = "func(";

				for(size_t i = 0; const BaseType::Function::Param& param : func_type.params){
					output += this->printType(param.typeID, context);

					switch(param.kind){
						break; case BaseType::Function::Param::Kind::READ: output += " read";
						break; case BaseType::Function::Param::Kind::MUT: output += " mut";
						break; case BaseType::Function::Param::Kind::IN: output += " in";
						break; case BaseType::Function::Param::Kind::C: output += " c";
					}

					if(i + 1 < func_type.params.size()){ output += ", "; }
				
					i += 1;
				}

				output += ')';

				
				if(func_type.attributes.isComptime){
					if(func_type.attributes.isRuntime){
						// no printing
					}else{
						output += " #ct";
					}

				}else{
					if(func_type.attributes.isRuntime){
						output += " #rt";
					}else{
						evo::debugFatalBreak("Not valid");
					}
				}

				if(func_type.attributes.isUnsafe){
					output += " #unsafe";
				}

				if(func_type.attributes.isNoReturn){
					output += " #noReturn";
				}

				switch(func_type.attributes.callingConvention){
					break; case pir::CallingConvention::FAST: // no printing
					break; case pir::CallingConvention::COLD:   output += " #callConv(@pthr.CallingConvention.COLD)";
					break; case pir::CallingConvention::C:      output += " #callConv(@pthr.CallingConvention.C)";
					break; case pir::CallingConvention::WIN_API:output += " #callConv(@pthr.CallingConvention.WIN_API)";
				}


				output += " -> ";

				if(func_type.hasNamedReturns){
					output += '(';

					for(size_t i = 0; const TypeInfo::VoidableID& ret_type : func_type.returnTypes){
						output += this->printType(ret_type, context); 

						if(i + 1 < func_type.params.size()){ output += ", "; }
					
						i += 1;
					}

					output += ')';

				}else{
					output += this->printType(func_type.returnTypes[0], context);
				}


				if(func_type.errorTypes.empty() == false){
					output += " <";

					for(size_t i = 0; const TypeInfo::VoidableID& err_type : func_type.errorTypes){
						output += this->printType(err_type, context); 

						if(i + 1 < func_type.params.size()){ output += ", "; }
					
						i += 1;
					}

					output += '>';
				}

				return output;
			} break;

			case BaseType::Kind::ARRAY: {
				const BaseType::Array& array = this->getArray(base_type_id.arrayID());

				auto builder = std::string();
				builder += '[';

				builder += this->printType(array.elementTypeID, context);

				builder += ':';

				for(size_t i = 0; uint64_t dimension : array.dimensions){
					builder += std::to_string(dimension);

					if(i + 1 < array.dimensions.size()){ builder += ","; }

					i += 1;
				}

				if(array.terminator.has_value()){
					if(this->isUnsignedIntegral(array.elementTypeID)){
						builder += ';';
						builder += array.terminator->getInt(
							unsigned(this->numBits(array.elementTypeID))
						).toString(false);

					}else if(this->isSignedIntegral(array.elementTypeID)){
						builder += ';';
						builder += array.terminator->getInt(
							unsigned(this->numBits(array.elementTypeID))
						).toString(true);

					}else if(this->isFloatingPoint(array.elementTypeID)){
						const BaseType::Primitive& primitive = this->getPrimitive(
							this->getTypeInfo(array.elementTypeID).baseTypeID().primitiveID()
						);

						builder += ';';

						switch(primitive.kind()){
							break; case Token::Kind::TYPE_F16:  builder += array.terminator->getF16().toString();
							break; case Token::Kind::TYPE_F32:  builder += array.terminator->getF32().toString();
							break; case Token::Kind::TYPE_F64:  builder += array.terminator->getF64().toString();
							break; case Token::Kind::TYPE_F80:  builder += array.terminator->getF80().toString();
							break; case Token::Kind::TYPE_F128: builder += array.terminator->getF128().toString();
							break; default: evo::debugFatalBreak("Unknown float type");
						}

					}else if(array.elementTypeID == TypeManager::getTypeBool()){
						builder += ';';
						builder += evo::boolStr(array.terminator->getBool());

					}else if(array.elementTypeID == TypeManager::getTypeChar()){
						builder += std::format(";'{}'", evo::printCharName(array.terminator->getChar()));
						
					}else{
						builder += ";<TERMINATOR>";
					}
				}

				builder += ']';

				return builder;
			} break;

			case BaseType::Kind::ARRAY_DEDUCER: {
				const BaseType::ArrayDeducer& array_deducer = this->getArrayDeducer(base_type_id.arrayDeducerID());

				auto builder = std::string();
				builder += '[';

				builder += this->printType(array_deducer.elementTypeID, context);

				builder += ':';

				for(size_t i = 0; const BaseType::ArrayDeducer::Dimension& dimension : array_deducer.dimensions){
					if(dimension.is<uint64_t>()){
						builder += std::to_string(dimension.as<uint64_t>());
						
					}else{
						const Token& token = context.getSourceManager()[array_deducer.sourceID]
							.getTokenBuffer()[dimension.as<Token::ID>()];

						if(token.kind() == Token::Kind::DEDUCER){
							builder += std::format("${}", token.getString());
						}else{
							evo::debugAssert(
								token.kind() == Token::Kind::ANONYMOUS_DEDUCER, "Unknown type deducer kind"
							);
							builder += "$$";
						}
					}

					if(i + 1 < array_deducer.dimensions.size()){ builder += ","; }

					i += 1;
				}

				if(array_deducer.terminator.is<core::GenericValue>()){
					if(this->isUnsignedIntegral(array_deducer.elementTypeID)){
						builder += ';';
						builder += array_deducer.terminator.as<core::GenericValue>().getInt(
							unsigned(this->numBits(array_deducer.elementTypeID))
						).toString(false);

					}else if(this->isSignedIntegral(array_deducer.elementTypeID)){
						builder += ';';
						builder += array_deducer.terminator.as<core::GenericValue>().getInt(
							unsigned(this->numBits(array_deducer.elementTypeID))
						).toString(true);

					}else if(this->isFloatingPoint(array_deducer.elementTypeID)){
						const BaseType::Primitive& primitive = this->getPrimitive(
							this->getTypeInfo(array_deducer.elementTypeID).baseTypeID().primitiveID()
						);

						builder += ';';

						switch(primitive.kind()){
							break; case Token::Kind::TYPE_F16:
								builder += array_deducer.terminator.as<core::GenericValue>().getF16().toString();

							break; case Token::Kind::TYPE_F32:
								builder += array_deducer.terminator.as<core::GenericValue>().getF32().toString();

							break; case Token::Kind::TYPE_F64:
								builder += array_deducer.terminator.as<core::GenericValue>().getF64().toString();

							break; case Token::Kind::TYPE_F80:
								builder += array_deducer.terminator.as<core::GenericValue>().getF80().toString();

							break; case Token::Kind::TYPE_F128:
								builder += array_deducer.terminator.as<core::GenericValue>().getF128().toString();

							break; default: evo::debugFatalBreak("Unknown float type");
						}

					}else if(array_deducer.elementTypeID == TypeManager::getTypeBool()){
						builder += ';';
						builder += evo::boolStr(array_deducer.terminator.as<core::GenericValue>().getBool());

					}else if(array_deducer.elementTypeID == TypeManager::getTypeChar()){
						builder += std::format(
							";'{}'", evo::printCharName(array_deducer.terminator.as<core::GenericValue>().getChar())
						);
						
					}else{
						builder += ";<TERMINATOR>";
					}

				}else if(array_deducer.terminator.is<Token::ID>()){
					const Token& token = context.getSourceManager()[array_deducer.sourceID]
						.getTokenBuffer()[array_deducer.terminator.as<Token::ID>()];

					if(token.kind() == Token::Kind::DEDUCER){
						return std::format("${}", token.getString());
					}else{
						evo::debugAssert(
							token.kind() == Token::Kind::ANONYMOUS_DEDUCER, "Unknown type deducer kind"
						);
						return "$$";
					}
				}

				builder += ']';

				return builder;
			} break;

			case BaseType::Kind::ARRAY_REF: {
				const BaseType::ArrayRef& array_ref = this->getArrayRef(base_type_id.arrayRefID());

				auto builder = std::string();
				builder += '[';

				builder += this->printType(array_ref.elementTypeID, context);

				builder += ':';


				if(array_ref.isMut){
					builder += "*mut";
				}else{
					builder += "*";
				}


				if(array_ref.dimensions.size() != 1 || array_ref.dimensions[0].isPtr() == false){
					builder += '(';

					for(size_t i = 0; const BaseType::ArrayRef::Dimension& dimension : array_ref.dimensions){
						if(dimension.isPtr()){
							builder += "*";
						}else{
							builder += std::to_string(dimension.length());
						}


						if(i + 1 < array_ref.dimensions.size()){
							builder += ",";
						}

						i += 1;
					}

					builder += ')';
				}



				if(array_ref.terminator.has_value()){
					if(this->isUnsignedIntegral(array_ref.elementTypeID)){
						builder += ';';
						builder += array_ref.terminator->getInt(
							unsigned(this->numBits(array_ref.elementTypeID))
						).toString(false);

					}else if(this->isSignedIntegral(array_ref.elementTypeID)){
						builder += ';';
						builder += array_ref.terminator->getInt(
							unsigned(this->numBits(array_ref.elementTypeID))
						).toString(true);

					}else if(this->isFloatingPoint(array_ref.elementTypeID)){
						const BaseType::Primitive& primitive = this->getPrimitive(
							this->getTypeInfo(array_ref.elementTypeID).baseTypeID().primitiveID()
						);

						builder += ';';

						switch(primitive.kind()){
							break; case Token::Kind::TYPE_F16:
								builder += array_ref.terminator->getF16().toString();

							break; case Token::Kind::TYPE_F32:
								builder += array_ref.terminator->getF32().toString();

							break; case Token::Kind::TYPE_F64:
								builder += array_ref.terminator->getF64().toString();

							break; case Token::Kind::TYPE_F80:
								builder += array_ref.terminator->getF80().toString();

							break; case Token::Kind::TYPE_F128:
								builder += array_ref.terminator->getF128().toString();

							break; default: evo::debugFatalBreak("Unknown float type");
						}

					}else if(array_ref.elementTypeID == TypeManager::getTypeBool()){
						builder += ';';
						builder += evo::boolStr(array_ref.terminator->getBool());

					}else if(array_ref.elementTypeID == TypeManager::getTypeChar()){
						builder += std::format(";'{}'", evo::printCharName(array_ref.terminator->getChar()));
						
					}else{
						builder += ";<TERMINATOR>";
					}
				}

				builder += ']';

				return builder;
			} break;

			case BaseType::Kind::ARRAY_REF_DEDUCER: {
				const BaseType::ArrayRefDeducer& array_ref_deducer =
					this->getArrayRefDeducer(base_type_id.arrayRefDeducerID());

				auto builder = std::string();
				builder += '[';

				builder += this->printType(array_ref_deducer.elementTypeID, context);

				builder += ':';


				if(array_ref_deducer.isMut){
					builder += "*mut";
				}else{
					builder += "*";
				}


				if(array_ref_deducer.dimensions.size() != 1 || array_ref_deducer.dimensions[0].isPtr() == false){
					builder += '(';

					for(
						size_t i = 0;
						const BaseType::ArrayRefDeducer::Dimension& dimension : array_ref_deducer.dimensions
					){
						if(dimension.isPtr()){
							builder += "*";

						}else if(dimension.isDeducer()){
							const Token& token = context.getSourceManager()[array_ref_deducer.sourceID]
								.getTokenBuffer()[dimension.deducer()];

							if(token.kind() == Token::Kind::DEDUCER){
								builder += std::format("${}", token.getString());
							}else{
								evo::debugAssert(
									token.kind() == Token::Kind::ANONYMOUS_DEDUCER, "Unknown type deducer kind"
								);
								builder += "$$";
							}

						}else{
							builder += std::to_string(dimension.length());
						}


						if(i + 1 < array_ref_deducer.dimensions.size()){
							builder += ",";
						}

						i += 1;
					}

					builder += ')';
				}



				if(array_ref_deducer.terminator.is<core::GenericValue>()){
					if(this->isUnsignedIntegral(array_ref_deducer.elementTypeID)){
						builder += ';';
						builder += array_ref_deducer.terminator.as<core::GenericValue>().getInt(
							unsigned(this->numBits(array_ref_deducer.elementTypeID))
						).toString(false);

					}else if(this->isSignedIntegral(array_ref_deducer.elementTypeID)){
						builder += ';';
						builder += array_ref_deducer.terminator.as<core::GenericValue>().getInt(
							unsigned(this->numBits(array_ref_deducer.elementTypeID))
						).toString(true);

					}else if(this->isFloatingPoint(array_ref_deducer.elementTypeID)){
						const BaseType::Primitive& primitive = this->getPrimitive(
							this->getTypeInfo(array_ref_deducer.elementTypeID).baseTypeID().primitiveID()
						);

						builder += ';';

						switch(primitive.kind()){
							break; case Token::Kind::TYPE_F16:
								builder += array_ref_deducer.terminator.as<core::GenericValue>().getF16().toString();

							break; case Token::Kind::TYPE_F32:
								builder += array_ref_deducer.terminator.as<core::GenericValue>().getF32().toString();

							break; case Token::Kind::TYPE_F64:
								builder += array_ref_deducer.terminator.as<core::GenericValue>().getF64().toString();

							break; case Token::Kind::TYPE_F80:
								builder += array_ref_deducer.terminator.as<core::GenericValue>().getF80().toString();

							break; case Token::Kind::TYPE_F128:
								builder += array_ref_deducer.terminator.as<core::GenericValue>().getF128().toString();

							break; default: evo::debugFatalBreak("Unknown float type");
						}

					}else if(array_ref_deducer.elementTypeID == TypeManager::getTypeBool()){
						builder += ';';
						builder += evo::boolStr(array_ref_deducer.terminator.as<core::GenericValue>().getBool());

					}else if(array_ref_deducer.elementTypeID == TypeManager::getTypeChar()){
						builder += std::format(
							";'{}'", evo::printCharName(array_ref_deducer.terminator.as<core::GenericValue>().getChar())
						);
						
					}else{
						builder += ";<TERMINATOR>";
					}

				}else if(array_ref_deducer.terminator.is<Token::ID>()){
					const Token& token = context.getSourceManager()[array_ref_deducer.sourceID]
						.getTokenBuffer()[array_ref_deducer.terminator.as<Token::ID>()];

					if(token.kind() == Token::Kind::DEDUCER){
						return std::format("${}", token.getString());
					}else{
						evo::debugAssert(
							token.kind() == Token::Kind::ANONYMOUS_DEDUCER, "Unknown type deducer kind"
						);
						return "$$";
					}
				}

				builder += ']';

				return builder;
			} break;

			case BaseType::Kind::ALIAS: {
				const BaseType::Alias::ID alias_id = base_type_id.aliasID();
				const BaseType::Alias& alias_type = this->getAlias(alias_id);

				auto output = this->get_parent_name(alias_type.parent, alias_type.sourceID, context);
				output += alias_type.getPrintName(context.getSourceManager());

				if(alias_type.isInstantiation() == false){
					return output;
				}

				const BaseType::AliasTemplate& alias_template_type = this->getAliasTemplate(*alias_type.templateID);

				const evo::SmallVector<BaseType::StructTemplate::Arg> template_args =
					alias_template_type.getInstantiationArgs(alias_type.instantiation);

				output += "<{";


				// TODO(PERF): 
				for(size_t i = 0; const BaseType::AliasTemplate::Arg& template_arg : template_args){
					if(template_arg.is<TypeInfo::VoidableID>()){
						output += this->printType(template_arg.as<TypeInfo::VoidableID>(), context);

					}else if(*alias_template_type.params[i].typeID == TypeManager::getTypeBool()){
						output += evo::boolStr(template_arg.as<core::GenericValue>().getBool());

					}else if(*alias_template_type.params[i].typeID == TypeManager::getTypeChar()){
						output += "'";
						output += template_arg.as<core::GenericValue>().getChar();
						output += "'";

					}else if(this->isUnsignedIntegral(*alias_template_type.params[i].typeID)){
						output += template_arg.as<core::GenericValue>().getInt(
							unsigned(this->numBits(*alias_template_type.params[i].typeID))
						).toString(false);

					}else if(this->isIntegral(*alias_template_type.params[i].typeID)){
						output += template_arg.as<core::GenericValue>().getInt(
							unsigned(this->numBits(*alias_template_type.params[i].typeID))
						).toString(true);

					}else if(this->isFloatingPoint(*alias_template_type.params[i].typeID)){
						const BaseType::Primitive& primitive = this->getPrimitive(
							this->getTypeInfo(*alias_template_type.params[i].typeID).baseTypeID().primitiveID()
						);

						const core::GenericValue& generic_value = template_arg.as<core::GenericValue>();

						switch(primitive.kind()){
							break; case Token::Kind::TYPE_F16:  output += generic_value.getF16().toString();
							break; case Token::Kind::TYPE_F32:  output += generic_value.getF32().toString();
							break; case Token::Kind::TYPE_F64:  output += generic_value.getF64().toString();
							break; case Token::Kind::TYPE_F80:  output += generic_value.getF80().toString();
							break; case Token::Kind::TYPE_F128: output += generic_value.getF128().toString();
							break; default: evo::debugFatalBreak("Unknown float type");
						}
						
					}else{
						output += "<EXPR>";
					}


					if(i + 1 < template_args.size()){
						output += ", ";
					}
				
					i += 1;
				}

				output += "}>";

				return output;
			} break;

			case BaseType::Kind::DISTINCT_ALIAS: {
				const BaseType::DistinctAlias::ID distinct_alias_id = base_type_id.distinctAliasID();
				const BaseType::DistinctAlias& distinct_alias_type = this->getDistinctAlias(distinct_alias_id);

				auto output = this->get_parent_name(distinct_alias_type.parent, distinct_alias_type.sourceID, context);
				output += distinct_alias_type.getPrintName(context.getSourceManager());

				if(distinct_alias_type.isInstantiation() == false){
					return output;
				}

				const BaseType::AliasTemplate& alias_template_type =
					this->getAliasTemplate(*distinct_alias_type.templateID);

				const evo::SmallVector<BaseType::StructTemplate::Arg> template_args =
					alias_template_type.getInstantiationArgs(distinct_alias_type.instantiation);

				output += "<{";


				// TODO(PERF): 
				for(size_t i = 0; const BaseType::AliasTemplate::Arg& template_arg : template_args){
					if(template_arg.is<TypeInfo::VoidableID>()){
						output += this->printType(template_arg.as<TypeInfo::VoidableID>(), context);

					}else if(*alias_template_type.params[i].typeID == TypeManager::getTypeBool()){
						output += evo::boolStr(template_arg.as<core::GenericValue>().getBool());

					}else if(*alias_template_type.params[i].typeID == TypeManager::getTypeChar()){
						output += "'";
						output += template_arg.as<core::GenericValue>().getChar();
						output += "'";

					}else if(this->isUnsignedIntegral(*alias_template_type.params[i].typeID)){
						output += template_arg.as<core::GenericValue>().getInt(
							unsigned(this->numBits(*alias_template_type.params[i].typeID))
						).toString(false);

					}else if(this->isIntegral(*alias_template_type.params[i].typeID)){
						output += template_arg.as<core::GenericValue>().getInt(
							unsigned(this->numBits(*alias_template_type.params[i].typeID))
						).toString(true);

					}else if(this->isFloatingPoint(*alias_template_type.params[i].typeID)){
						const BaseType::Primitive& primitive = this->getPrimitive(
							this->getTypeInfo(*alias_template_type.params[i].typeID).baseTypeID().primitiveID()
						);

						const core::GenericValue& generic_value = template_arg.as<core::GenericValue>();

						switch(primitive.kind()){
							break; case Token::Kind::TYPE_F16:  output += generic_value.getF16().toString();
							break; case Token::Kind::TYPE_F32:  output += generic_value.getF32().toString();
							break; case Token::Kind::TYPE_F64:  output += generic_value.getF64().toString();
							break; case Token::Kind::TYPE_F80:  output += generic_value.getF80().toString();
							break; case Token::Kind::TYPE_F128: output += generic_value.getF128().toString();
							break; default: evo::debugFatalBreak("Unknown float type");
						}
						
					}else{
						output += "<EXPR>";
					}


					if(i + 1 < template_args.size()){
						output += ", ";
					}
				
					i += 1;
				}

				output += "}>";

				return output;
			} break;

			case BaseType::Kind::ALIAS_TEMPLATE: {
				const BaseType::AliasTemplate::ID alias_template_id = base_type_id.aliasTemplateID();
				const BaseType::AliasTemplate& alias_template_type = this->getAliasTemplate(alias_template_id);

				return this->get_parent_name(alias_template_type.parent, alias_template_type.sourceID, context) +
					std::string(alias_template_type.getPrintName(context.getSourceManager()));
			} break;

			case BaseType::Kind::ALIAS_TEMPLATE_DEDUCER: {
				const BaseType::AliasTemplateDeducer& alias_template_deducer_info = this->getAliasTemplateDeducer(
					base_type_id.aliasTemplateDeducerID()
				);

				const BaseType::AliasTemplate& alias_template = this->getAliasTemplate(
					alias_template_deducer_info.aliasTemplateID
				);


				std::string builder = this->get_parent_name(alias_template.parent, alias_template.sourceID, context);
				builder += this->printType(BaseType::ID(alias_template_deducer_info.aliasTemplateID), context);
				builder += "<{";


				// TODO(PERF): 
				for(size_t i = 0; const BaseType::AliasTemplate::Arg& template_arg : alias_template_deducer_info.args){
					if(template_arg.is<TypeInfo::VoidableID>()){
						builder += this->printType(template_arg.as<TypeInfo::VoidableID>(), context);

					}else if(*alias_template.params[i].typeID == TypeManager::getTypeBool()){
						builder += evo::boolStr(template_arg.as<core::GenericValue>().getBool());

					}else if(*alias_template.params[i].typeID == TypeManager::getTypeChar()){
						builder += "'";
						builder += template_arg.as<core::GenericValue>().getChar();
						builder += "'";

					}else if(this->isUnsignedIntegral(*alias_template.params[i].typeID)){
						builder += template_arg.as<core::GenericValue>().getInt(
							unsigned(this->numBits(*alias_template.params[i].typeID))
						).toString(false);

					}else if(this->isIntegral(*alias_template.params[i].typeID)){
						builder += template_arg.as<core::GenericValue>().getInt(
							unsigned(this->numBits(*alias_template.params[i].typeID))
						).toString(true);

					}else if(this->isFloatingPoint(*alias_template.params[i].typeID)){
						const BaseType::Primitive& primitive = this->getPrimitive(
							this->getTypeInfo(*alias_template.params[i].typeID).baseTypeID().primitiveID()
						);

						const core::GenericValue& generic_value = template_arg.as<core::GenericValue>();

						switch(primitive.kind()){
							break; case Token::Kind::TYPE_F16:  builder += generic_value.getF16().toString();
							break; case Token::Kind::TYPE_F32:  builder += generic_value.getF32().toString();
							break; case Token::Kind::TYPE_F64:  builder += generic_value.getF64().toString();
							break; case Token::Kind::TYPE_F80:  builder += generic_value.getF80().toString();
							break; case Token::Kind::TYPE_F128: builder += generic_value.getF128().toString();
							break; default: evo::debugFatalBreak("Unknown float type");
						}
						
					}else{
						builder += "<EXPR>";
					}


					if(i + 1 < alias_template_deducer_info.args.size()){
						builder += ", ";
					}
				
					i += 1;
				}

				builder += "}>";

				return builder;
			} break;

			case BaseType::Kind::STRUCT: {
				const BaseType::Struct::ID struct_id = base_type_id.structID();
				const BaseType::Struct& struct_info = this->getStruct(struct_id);

				const std::string_view struct_name = struct_info.getPrintName(context.getSourceManager());

				auto builder = this->get_parent_name(struct_info.parent, struct_info.sourceID, context);

				builder += struct_name;

				if(struct_info.templateID.has_value() == false){
					return builder;
				}

				const BaseType::StructTemplate& struct_template = this->getStructTemplate(*struct_info.templateID);

				builder += "<{";

				const evo::SmallVector<BaseType::StructTemplate::Arg> template_args =
					struct_template.getInstantiationArgs(struct_info.instantiation);


				// TODO(PERF): 
				for(size_t i = 0; const BaseType::StructTemplate::Arg& template_arg : template_args){
					if(template_arg.is<TypeInfo::VoidableID>()){
						builder += this->printType(template_arg.as<TypeInfo::VoidableID>(), context);

					}else if(*struct_template.params[i].typeID == TypeManager::getTypeBool()){
						builder += evo::boolStr(template_arg.as<core::GenericValue>().getBool());

					}else if(*struct_template.params[i].typeID == TypeManager::getTypeChar()){
						builder += "'";
						builder += template_arg.as<core::GenericValue>().getChar();
						builder += "'";

					}else if(this->isUnsignedIntegral(*struct_template.params[i].typeID)){
						builder += template_arg.as<core::GenericValue>().getInt(
							unsigned(this->numBits(*struct_template.params[i].typeID))
						).toString(false);

					}else if(this->isIntegral(*struct_template.params[i].typeID)){
						builder += template_arg.as<core::GenericValue>().getInt(
							unsigned(this->numBits(*struct_template.params[i].typeID))
						).toString(true);

					}else if(this->isFloatingPoint(*struct_template.params[i].typeID)){
						const BaseType::Primitive& primitive = this->getPrimitive(
							this->getTypeInfo(*struct_template.params[i].typeID).baseTypeID().primitiveID()
						);

						const core::GenericValue& generic_value = template_arg.as<core::GenericValue>();

						switch(primitive.kind()){
							break; case Token::Kind::TYPE_F16:  builder += generic_value.getF16().toString();
							break; case Token::Kind::TYPE_F32:  builder += generic_value.getF32().toString();
							break; case Token::Kind::TYPE_F64:  builder += generic_value.getF64().toString();
							break; case Token::Kind::TYPE_F80:  builder += generic_value.getF80().toString();
							break; case Token::Kind::TYPE_F128: builder += generic_value.getF128().toString();
							break; default: evo::debugFatalBreak("Unknown float type");
						}
						
					}else{
						builder += "<EXPR>";
					}


					if(i + 1 < template_args.size()){
						builder += ", ";
					}
				
					i += 1;
				}

				builder += "}>";

				return builder;
			} break;

			case BaseType::Kind::STRUCT_TEMPLATE: {
				const BaseType::StructTemplate::ID struct_template_id = base_type_id.structTemplateID();
				const BaseType::StructTemplate& struct_template_info = this->getStructTemplate(struct_template_id);

				const TokenBuffer& token_buffer =
					context.getSourceManager()[struct_template_info.sourceID].getTokenBuffer();

				return this->get_parent_name(struct_template_info.parent, struct_template_info.sourceID, context) +
					std::string(token_buffer[struct_template_info.identTokenID].getPrintName());
			} break;

			case BaseType::Kind::STRUCT_TEMPLATE_DEDUCER: {
				const BaseType::StructTemplateDeducer& struct_template_deducer_info = this->getStructTemplateDeducer(
					base_type_id.structTemplateDeducerID()
				);

				const BaseType::StructTemplate& struct_template = this->getStructTemplate(
					struct_template_deducer_info.structTemplateID
				);


				std::string builder = this->get_parent_name(struct_template.parent, struct_template.sourceID, context);
				builder += this->printType(BaseType::ID(struct_template_deducer_info.structTemplateID), context);
				builder += "<{";


				// TODO(PERF): 
				for(size_t i = 0; const BaseType::StructTemplate::Arg& template_arg : struct_template_deducer_info.args){
					if(template_arg.is<TypeInfo::VoidableID>()){
						builder += this->printType(template_arg.as<TypeInfo::VoidableID>(), context);

					}else if(*struct_template.params[i].typeID == TypeManager::getTypeBool()){
						builder += evo::boolStr(template_arg.as<core::GenericValue>().getBool());

					}else if(*struct_template.params[i].typeID == TypeManager::getTypeChar()){
						builder += "'";
						builder += template_arg.as<core::GenericValue>().getChar();
						builder += "'";

					}else if(this->isUnsignedIntegral(*struct_template.params[i].typeID)){
						builder += template_arg.as<core::GenericValue>().getInt(
							unsigned(this->numBits(*struct_template.params[i].typeID))
						).toString(false);

					}else if(this->isIntegral(*struct_template.params[i].typeID)){
						builder += template_arg.as<core::GenericValue>().getInt(
							unsigned(this->numBits(*struct_template.params[i].typeID))
						).toString(true);

					}else if(this->isFloatingPoint(*struct_template.params[i].typeID)){
						const BaseType::Primitive& primitive = this->getPrimitive(
							this->getTypeInfo(*struct_template.params[i].typeID).baseTypeID().primitiveID()
						);

						const core::GenericValue& generic_value = template_arg.as<core::GenericValue>();

						switch(primitive.kind()){
							break; case Token::Kind::TYPE_F16:  builder += generic_value.getF16().toString();
							break; case Token::Kind::TYPE_F32:  builder += generic_value.getF32().toString();
							break; case Token::Kind::TYPE_F64:  builder += generic_value.getF64().toString();
							break; case Token::Kind::TYPE_F80:  builder += generic_value.getF80().toString();
							break; case Token::Kind::TYPE_F128: builder += generic_value.getF128().toString();
							break; default: evo::debugFatalBreak("Unknown float type");
						}
						
					}else{
						builder += "<EXPR>";
					}


					if(i + 1 < struct_template_deducer_info.args.size()){
						builder += ", ";
					}
				
					i += 1;
				}

				builder += "}>";

				return builder;
			} break;

			case BaseType::Kind::UNION: {
				const BaseType::Union::ID union_id = base_type_id.unionID();
				const BaseType::Union& union_type = this->getUnion(union_id);

				return this->get_parent_name(union_type.parent, union_type.sourceID, context)
					+ std::string(union_type.getPrintName(context.getSourceManager()));
			} break;

			case BaseType::Kind::ENUM: {
				const BaseType::Enum::ID enum_id = base_type_id.enumID();
				const BaseType::Enum& enum_type = this->getEnum(enum_id);

				return this->get_parent_name(enum_type.parent, enum_type.sourceID, context)
					+ std::string(enum_type.getPrintName(context.getSourceManager()));
			} break;

			case BaseType::Kind::TYPE_DEDUCER: {
				const BaseType::TypeDeducer::ID type_deducer_id = base_type_id.typeDeducerID();
				const BaseType::TypeDeducer& type_deducer = this->getTypeDeducer(type_deducer_id);

				if(type_deducer.sourceID.has_value() == false){
					return "$$";
				}

				const Token& token =
					context.getSourceManager()[*type_deducer.sourceID].getTokenBuffer()[*type_deducer.identTokenID];

				if(token.kind() == Token::Kind::DEDUCER){
					return std::format("${}", token.getString());
				}else{
					evo::debugAssert(
						token.kind() == Token::Kind::ANONYMOUS_DEDUCER, "Unknown type deducer kind"
					);
					return "$$";
				}
			} break;

			case BaseType::Kind::INTERFACE: {
				const BaseType::Interface::ID interface_id = base_type_id.interfaceID();
				const BaseType::Interface& interface_type = this->getInterface(interface_id);

				return this->get_parent_name(interface_type.parent, interface_type.sourceID, context)
					+ std::string(interface_type.getPrintName(context.getSourceManager()));
			} break;

			case BaseType::Kind::POLY_INTERFACE_REF: {
				const BaseType::PolyInterfaceRef::ID poly_interface_ref_id = base_type_id.polyInterfaceRefID();
				const BaseType::PolyInterfaceRef& poly_interface_ref_info =
					this->getPolyInterfaceRef(poly_interface_ref_id);
					
				return std::format(
					"impl({}:{})",
					poly_interface_ref_info.isMut ? "*mut" : "*",
					this->printType(
						poly_interface_ref_info.interfaceIDAsBaseTypeID(),
						context
					)
				);
			} break;

			case BaseType::Kind::INTERFACE_MAP: {
				const BaseType::InterfaceMap& interface_map_info = this->getInterfaceMap(base_type_id.interfaceMapID());
				
				return std::format(
					"impl({}:{})",
					this->printType(interface_map_info.underlyingTypeID, context),
					this->printType(
						interface_map_info.interfaceIDAsBaseTypeID(), context
					)
				);
			} break;

			case BaseType::Kind::INTERFACE_PTR_MAP: {
				const BaseType::InterfacePtrMap& interface_ptr_map_info =
					this->getInterfacePtrMap(base_type_id.interfacePtrMapID());

				return std::format(
					"impl{}({}:{})",
					interface_ptr_map_info.isMut ? "*mut" : "*",
					this->printType(interface_ptr_map_info.targetTypeID, context),
					this->printType(interface_ptr_map_info.interfaceIDAsBaseTypeID(), context)
				);
			} break;
		}

		evo::debugFatalBreak("Unknown or unsuport base-type kind");
	}



	template<TypeManager::SpecialMember SPECIAL_MEMBER, TypeManager::SpecialMemberProp SPECIAL_MEMBER_PROP>
	auto TypeManager::special_member_prop_check(TypeInfo::ID id, const sema::SemaBuffer* sema_buffer) const -> bool {
		if constexpr(SPECIAL_MEMBER == SpecialMember::DEFAULT_NEW){

		}else if constexpr(SPECIAL_MEMBER == SpecialMember::DELETE){
			static_assert(SPECIAL_MEMBER_PROP != SpecialMemberProp::AT_ALL, "invalid special member prop check");
			static_assert(SPECIAL_MEMBER_PROP != SpecialMemberProp::NO_ERROR, "invalid special member prop check");
			static_assert(SPECIAL_MEMBER_PROP != SpecialMemberProp::SAFE, "invalid special member prop check");
			
		}else if constexpr(SPECIAL_MEMBER == SpecialMember::COPY){
			
		}else if constexpr(SPECIAL_MEMBER == SpecialMember::MOVE){

		}else if constexpr(SPECIAL_MEMBER == SpecialMember::COMPARE){
			
		}else{
			static_assert(false, "Unknown special member");
		}

		if constexpr(
			SPECIAL_MEMBER_PROP != SpecialMemberProp::AT_ALL
			&& SPECIAL_MEMBER_PROP != SpecialMemberProp::TRIVIAL
			&& SPECIAL_MEMBER_PROP != SpecialMemberProp::COMPTIME
			&& SPECIAL_MEMBER_PROP != SpecialMemberProp::RUNTIME
			&& SPECIAL_MEMBER_PROP != SpecialMemberProp::NO_ERROR
			&& SPECIAL_MEMBER_PROP != SpecialMemberProp::SAFE
		){
			static_assert(false, "Unknown special member prop");
		}


		const TypeInfo& type_info = this->getTypeInfo(id);

		if constexpr(SPECIAL_MEMBER == SpecialMember::DEFAULT_NEW){
			if constexpr(
				SPECIAL_MEMBER_PROP == SpecialMemberProp::AT_ALL
				|| SPECIAL_MEMBER_PROP == SpecialMemberProp::NO_ERROR
				|| SPECIAL_MEMBER_PROP == SpecialMemberProp::COMPTIME
				|| SPECIAL_MEMBER_PROP == SpecialMemberProp::RUNTIME
				|| SPECIAL_MEMBER_PROP == SpecialMemberProp::SAFE
			){
				if(type_info.qualifiers().empty()){
					return this->special_member_prop_check<SPECIAL_MEMBER, SPECIAL_MEMBER_PROP>(
						type_info.baseTypeID(), sema_buffer
					);
				}

				if(type_info.qualifiers().back().isOptional){ return true; }
				return false;

			}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::TRIVIAL){
				if(type_info.qualifiers().empty() == false){ return false; }
				return this->isTriviallyDefaultInitializable(type_info.baseTypeID());
			}

		}else if constexpr(SPECIAL_MEMBER == SpecialMember::DELETE){
			for(const TypeInfo::Qualifier& qualifier : type_info.qualifiers()){
				if(qualifier.isPtr){ return true; }
			}

			return this->special_member_prop_check<SPECIAL_MEMBER, SPECIAL_MEMBER_PROP>(
				type_info.baseTypeID(), sema_buffer
			);

		}else if constexpr(SPECIAL_MEMBER == SpecialMember::COPY || SPECIAL_MEMBER == SpecialMember::MOVE){
			for(const TypeInfo::Qualifier& qualifier : type_info.qualifiers()){
				if(qualifier.isPtr){ return true; }
			}

			return this->special_member_prop_check<SPECIAL_MEMBER, SPECIAL_MEMBER_PROP>(
				type_info.baseTypeID(), sema_buffer
			);

		}else if constexpr(SPECIAL_MEMBER == SpecialMember::COMPARE){
			for(const TypeInfo::Qualifier& qualifier : type_info.qualifiers()){
				if(qualifier.isPtr){ return true; }
			}

			return this->special_member_prop_check<SPECIAL_MEMBER, SPECIAL_MEMBER_PROP>(
				type_info.baseTypeID(), sema_buffer
			);
		}
	}


	template<TypeManager::SpecialMember SPECIAL_MEMBER, TypeManager::SpecialMemberProp SPECIAL_MEMBER_PROP>
	auto TypeManager::special_member_prop_check(BaseType::ID id, const sema::SemaBuffer* sema_buffer) const -> bool {
		if constexpr(SPECIAL_MEMBER == SpecialMember::DEFAULT_NEW){

		}else if constexpr(SPECIAL_MEMBER == SpecialMember::DELETE){
			static_assert(SPECIAL_MEMBER_PROP != SpecialMemberProp::AT_ALL, "invalid special member prop check");
			static_assert(SPECIAL_MEMBER_PROP != SpecialMemberProp::NO_ERROR, "invalid special member prop check");
			static_assert(SPECIAL_MEMBER_PROP != SpecialMemberProp::SAFE, "invalid special member prop check");
			
		}else if constexpr(SPECIAL_MEMBER == SpecialMember::COPY){
			
		}else if constexpr(SPECIAL_MEMBER == SpecialMember::MOVE){

		}else if constexpr(SPECIAL_MEMBER == SpecialMember::COMPARE){
			
		}else{
			static_assert(false, "Unknown special member");
		}

		if constexpr(
			SPECIAL_MEMBER_PROP != SpecialMemberProp::AT_ALL
			&& SPECIAL_MEMBER_PROP != SpecialMemberProp::TRIVIAL
			&& SPECIAL_MEMBER_PROP != SpecialMemberProp::COMPTIME
			&& SPECIAL_MEMBER_PROP != SpecialMemberProp::RUNTIME
			&& SPECIAL_MEMBER_PROP != SpecialMemberProp::NO_ERROR
			&& SPECIAL_MEMBER_PROP != SpecialMemberProp::SAFE
		){
			static_assert(false, "Unknown special member prop");
		}


		switch(id.kind()){
			case BaseType::Kind::DUMMY: {
				evo::debugFatalBreak("Invalid type");
			} break;

			case BaseType::Kind::PRIMITIVE: {
				const BaseType::Primitive& primitive = this->getPrimitive(id.primitiveID());

				if constexpr(SPECIAL_MEMBER == SpecialMember::DEFAULT_NEW){
					if(primitive.kind() == Token::Kind::TYPE_RAWPTR || primitive.kind() == Token::Kind::TYPE_TYPEID){
						return false;
					}

					return true;

				}else if constexpr(SPECIAL_MEMBER == SpecialMember::COMPARE){
					return !this->isFloatingPoint(id);

				}else{
					return true;
				}
			} break;

			case BaseType::Kind::FUNCTION: {
				if constexpr(
					SPECIAL_MEMBER == SpecialMember::DEFAULT_NEW && SPECIAL_MEMBER_PROP == SpecialMemberProp::TRIVIAL
				){
					return false;
				
				}else{
					return true;
				}
			} break;

			case BaseType::Kind::ARRAY: {
				const BaseType::Array& array_type = this->getArray(id.arrayID());

				if constexpr(
					SPECIAL_MEMBER == SpecialMember::COMPARE && SPECIAL_MEMBER_PROP == SpecialMemberProp::TRIVIAL
				){
					if(this->isTriviallyComparable(array_type.elementTypeID) == false){ return false; }
					return this->numBits(array_type.elementTypeID, true)
						== this->numBits(array_type.elementTypeID, false);

				}else{
					if constexpr(
						SPECIAL_MEMBER == SpecialMember::DEFAULT_NEW
						&& SPECIAL_MEMBER_PROP == SpecialMemberProp::TRIVIAL
					){
						if(array_type.terminator.has_value()){ return false; }
					}

					return this->special_member_prop_check<SPECIAL_MEMBER, SPECIAL_MEMBER_PROP>(
						array_type.elementTypeID, sema_buffer
					);
				}
			} break;

			case BaseType::Kind::ARRAY_REF: {
				if constexpr(
					SPECIAL_MEMBER == SpecialMember::DEFAULT_NEW && SPECIAL_MEMBER_PROP == SpecialMemberProp::TRIVIAL
				){
					return false;

				}else if constexpr(SPECIAL_MEMBER == SpecialMember::COMPARE){
					if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::TRIVIAL){
						return false;
					}else{
						const BaseType::ArrayRef& array_ref = this->getArrayRef(id.arrayRefID());
						return this->special_member_prop_check<SPECIAL_MEMBER, SPECIAL_MEMBER_PROP>(
							array_ref.elementTypeID, sema_buffer
						);
					}
				}else{
					return true;
				}
			} break;

			case BaseType::Kind::ALIAS: {
				const BaseType::Alias& alias = this->getAlias(id.aliasID());
				return this->special_member_prop_check<SPECIAL_MEMBER, SPECIAL_MEMBER_PROP>(
					alias.aliasedType, sema_buffer
				);
			} break;

			case BaseType::Kind::DISTINCT_ALIAS: {
				const BaseType::DistinctAlias& alias = this->getDistinctAlias(id.distinctAliasID());
				return this->special_member_prop_check<SPECIAL_MEMBER, SPECIAL_MEMBER_PROP>(
					alias.underlyingType, sema_buffer
				);
			} break;



			case BaseType::Kind::STRUCT: {
				const BaseType::Struct& struct_type = this->getStruct(id.structID());

				if constexpr(SPECIAL_MEMBER == SpecialMember::DEFAULT_NEW){
					if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::AT_ALL){
						return struct_type.isDefaultInitializable;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::TRIVIAL){
						return struct_type.isTriviallyDefaultInitializable;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::COMPTIME){
						return struct_type.isComptimeDefaultInitializable;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::RUNTIME){
						return struct_type.isRuntimeDefaultInitializable;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::NO_ERROR){
						return struct_type.isNoErrorDefaultInitializable;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::SAFE){
						return struct_type.isSafeDefaultInitializable;
					}

				}else if constexpr(SPECIAL_MEMBER == SpecialMember::DELETE){
					if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::TRIVIAL){
						return struct_type.deleteOverload.load().has_value() == false;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::COMPTIME){
						const std::optional<sema::Func::ID> delete_overload = struct_type.deleteOverload.load();
						if(delete_overload.has_value() == false){ return true; }
						return this->getFunction(sema_buffer->getFunc(*delete_overload).typeID).attributes.isComptime;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::RUNTIME){
						const std::optional<sema::Func::ID> delete_overload = struct_type.deleteOverload.load();
						if(delete_overload.has_value() == false){ return true; }
						return this->getFunction(sema_buffer->getFunc(*delete_overload).typeID).attributes.isRuntime;
					}

				}else if constexpr(SPECIAL_MEMBER == SpecialMember::COPY){
					const BaseType::Struct::DeletableOverload copy_overload = struct_type.copyInitOverload.load();

					if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::AT_ALL){
						return copy_overload.wasDeleted() == false;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::TRIVIAL){
						return copy_overload.wasDeleted() == false && copy_overload.wasExplicitlyDeclared() == false;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::COMPTIME){
						if(copy_overload.wasDeleted()){ return false; }
						if(copy_overload.wasExplicitlyDeclared() == false){ return true; }
						return this->getFunction(
							sema_buffer->getFunc(copy_overload.funcID()).typeID
						).attributes.isComptime;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::RUNTIME){
						if(copy_overload.wasDeleted()){ return false; }
						if(copy_overload.wasExplicitlyDeclared() == false){ return true; }
						return this->getFunction(
							sema_buffer->getFunc(copy_overload.funcID()).typeID
						).attributes.isRuntime;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::NO_ERROR){
						if(copy_overload.wasDeleted()){ return false; }
						if(copy_overload.wasExplicitlyDeclared() == false){ return true; }

						const sema::Func& copy_overload_sema_func = sema_buffer->getFunc(copy_overload.funcID());
						return this->getFunction(copy_overload_sema_func.typeID).hasErrorReturn() == false;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::SAFE){
						if(copy_overload.wasDeleted()){ return false; }
						if(copy_overload.wasExplicitlyDeclared() == false){ return true; }

						const sema::Func& copy_overload_sema_func = sema_buffer->getFunc(copy_overload.funcID());
						return this->getFunction(copy_overload_sema_func.typeID).attributes.isUnsafe == false;
					}

				}else if constexpr(SPECIAL_MEMBER == SpecialMember::MOVE){
					const BaseType::Struct::DeletableOverload move_overload = struct_type.moveInitOverload.load();

					if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::AT_ALL){
						return move_overload.wasDeleted() == false;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::TRIVIAL){
						return move_overload.wasDeleted() == false && move_overload.wasExplicitlyDeclared() == false;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::COMPTIME){
						if(move_overload.wasDeleted()){ return false; }
						if(move_overload.wasExplicitlyDeclared() == false){ return true; }
						return this->getFunction(
							sema_buffer->getFunc(move_overload.funcID()).typeID
						).attributes.isComptime;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::RUNTIME){
						if(move_overload.wasDeleted()){ return false; }
						if(move_overload.wasExplicitlyDeclared() == false){ return true; }
						return this->getFunction(
							sema_buffer->getFunc(move_overload.funcID()).typeID
						).attributes.isRuntime;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::NO_ERROR){
						if(move_overload.wasDeleted()){ return false; }
						if(move_overload.wasExplicitlyDeclared() == false){ return true; }

						const sema::Func& move_overload_sema_func = sema_buffer->getFunc(move_overload.funcID());
						return this->getFunction(move_overload_sema_func.typeID).hasErrorReturn() == false;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::SAFE){
						if(move_overload.wasDeleted()){ return false; }
						if(move_overload.wasExplicitlyDeclared() == false){ return true; }

						const sema::Func& move_overload_sema_func = sema_buffer->getFunc(move_overload.funcID());
						return this->getFunction(move_overload_sema_func.typeID).attributes.isUnsafe == false;
					}

				}else if constexpr(SPECIAL_MEMBER == SpecialMember::COMPARE){
					if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::AT_ALL){
						const auto [begin_overloads_range, end_overloads_range] = 
							struct_type.infixOverloads.equal_range(Token::lookupKind("=="));

						const auto overloads_range = evo::IterRange(begin_overloads_range, end_overloads_range);

						for(const auto& [_, sema_func_id] : overloads_range){
							const sema::Func& sema_func = sema_buffer->getFunc(sema_func_id);
							const BaseType::Function& func_type = this->getFunction(sema_func.typeID);

							if(func_type.params[0].typeID == func_type.params[1].typeID){ return true; }
						}

						return false;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::TRIVIAL){
						return struct_type.isTriviallyComparable;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::COMPTIME){
						const auto [begin_overloads_range, end_overloads_range] = 
							struct_type.infixOverloads.equal_range(Token::lookupKind("=="));

						const auto overloads_range = evo::IterRange(begin_overloads_range, end_overloads_range);

						for(const auto& [_, sema_func_id] : overloads_range){
							const sema::Func& sema_func = sema_buffer->getFunc(sema_func_id);
							const BaseType::Function& func_type = this->getFunction(sema_func.typeID);

							if(func_type.params[0].typeID == func_type.params[1].typeID){
								return func_type.attributes.isComptime;
							}
						}

						return false;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::RUNTIME){
						const auto [begin_overloads_range, end_overloads_range] = 
							struct_type.infixOverloads.equal_range(Token::lookupKind("=="));

						const auto overloads_range = evo::IterRange(begin_overloads_range, end_overloads_range);

						for(const auto& [_, sema_func_id] : overloads_range){
							const sema::Func& sema_func = sema_buffer->getFunc(sema_func_id);
							const BaseType::Function& func_type = this->getFunction(sema_func.typeID);

							if(func_type.params[0].typeID == func_type.params[1].typeID){
								return func_type.attributes.isRuntime;
							}
						}

						return false;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::NO_ERROR){
						const auto [begin_overloads_range, end_overloads_range] = 
							struct_type.infixOverloads.equal_range(Token::lookupKind("=="));

						const auto overloads_range = evo::IterRange(begin_overloads_range, end_overloads_range);

						for(const auto& [_, sema_func_id] : overloads_range){
							const sema::Func& sema_func = sema_buffer->getFunc(sema_func_id);
							const BaseType::Function& func_type = this->getFunction(sema_func.typeID);

							if(func_type.params[0].typeID == func_type.params[1].typeID){
								return func_type.hasErrorReturn();
							}
						}

						return false;

					}else if constexpr(SPECIAL_MEMBER_PROP == SpecialMemberProp::SAFE){
						const auto [begin_overloads_range, end_overloads_range] = 
							struct_type.infixOverloads.equal_range(Token::lookupKind("=="));

						const auto overloads_range = evo::IterRange(begin_overloads_range, end_overloads_range);

						for(const auto& [_, sema_func_id] : overloads_range){
							const sema::Func& sema_func = sema_buffer->getFunc(sema_func_id);
							const BaseType::Function& func_type = this->getFunction(sema_func.typeID);

							if(func_type.params[0].typeID == func_type.params[1].typeID){
								return !func_type.attributes.isUnsafe;
							}
						}

						return false;
					}
				}
			} break;

			case BaseType::Kind::UNION: {
				const BaseType::Union& union_info = this->getUnion(id.unionID());


				if(union_info.isManualLifetime){
					if constexpr(SPECIAL_MEMBER == SpecialMember::COMPARE){
						return false;

					}else{
						return true;
					}
					
				}else if(union_info.isUntagged){
					if constexpr(SPECIAL_MEMBER == SpecialMember::DEFAULT_NEW){
						return false;

					}else if constexpr(SPECIAL_MEMBER == SpecialMember::COMPARE){
						return false;

					}else{
						return true;
					}

				}else{
					if constexpr(SPECIAL_MEMBER == SpecialMember::DEFAULT_NEW){
						return false;

					}else{
						for(const BaseType::Union::Field& field : union_info.fields){
							if(field.typeID.isVoid()){ continue; }

							if(this->special_member_prop_check<SPECIAL_MEMBER, SPECIAL_MEMBER_PROP>(
								field.typeID.asTypeID(), sema_buffer
							) == false){
								return false;
							}

							if constexpr(
								SPECIAL_MEMBER != SpecialMember::DELETE // only check for copy, move, compare
								&& SPECIAL_MEMBER_PROP != SpecialMemberProp::NO_ERROR
							){
								if(this->special_member_prop_check<SPECIAL_MEMBER, SpecialMemberProp::NO_ERROR>(
									field.typeID.asTypeID(), sema_buffer
								) == false){
									return false;
								}
							}
						}

						return true;
					}
				}
			} break;

			case BaseType::Kind::ENUM: {
				if constexpr(SPECIAL_MEMBER == SpecialMember::DEFAULT_NEW){
					return false;
				}else{
					return true;
				}
			} break;

			case BaseType::Kind::POLY_INTERFACE_REF: {
				evo::debugAssert(this->isTypeDeducer(id) == false, "Invalid to check with this type");

				if constexpr(SPECIAL_MEMBER == SpecialMember::DEFAULT_NEW){
					return false;
				}else{
					return true;
				}
			} break;

			case BaseType::Kind::INTERFACE_MAP: {
				evo::debugAssert(this->isTypeDeducer(id) == false, "Invalid to check with this type");

				const BaseType::InterfaceMap& interface_map_info = this->getInterfaceMap(id.interfaceMapID());

				return this->special_member_prop_check<SPECIAL_MEMBER, SPECIAL_MEMBER_PROP>(
					interface_map_info.underlyingTypeID, sema_buffer
				);
			} break;

			case BaseType::Kind::INTERFACE_PTR_MAP: {
				evo::debugAssert(this->isTypeDeducer(id) == false, "Invalid to check with this type");

				if constexpr(SPECIAL_MEMBER == SpecialMember::DEFAULT_NEW){
					return false;
				}else{
					return true;
				}
			} break;

			case BaseType::Kind::ARRAY_DEDUCER:   case BaseType::Kind::ARRAY_REF_DEDUCER:
			case BaseType::Kind::ALIAS_TEMPLATE:  case BaseType::Kind::ALIAS_TEMPLATE_DEDUCER:
			case BaseType::Kind::STRUCT_TEMPLATE: case BaseType::Kind::STRUCT_TEMPLATE_DEDUCER:
			case BaseType::Kind::TYPE_DEDUCER:    case BaseType::Kind::INTERFACE: {
				evo::debugFatalBreak("Invalid to check with this type");
			} break;
		}
		evo::debugFatalBreak("Unknown or unsupported BaseType");
	}




	auto TypeManager::get_parent_name(
		std::optional<EncapsulatingSymbolID> parent,
		evo::Variant<SourceID, CFamilySourceID, BuiltinModuleID> source_id,
		const Context& context
	) const -> std::string {
		auto output = std::string();

		if(parent.has_value()){
			parent->visit([&](const auto& parent_id) -> void {
				using ParentIDType = std::decay_t<decltype(parent_id)>;

				if constexpr(
					std::is_same<ParentIDType, BaseType::Struct::ID>()
					|| std::is_same<ParentIDType, BaseType::Union::ID>()
					|| std::is_same<ParentIDType, BaseType::Enum::ID>()
					|| std::is_same<ParentIDType, BaseType::Interface::ID>()
				){
					output = this->printType(BaseType::ID(parent_id), context);
					output += '.';

				}else if constexpr(std::is_same<ParentIDType, BaseType::StructTemplate::ID>()){
					const BaseType::StructTemplate& struct_template = this->getStructTemplate(parent_id);

					if(struct_template.parent.has_value()){
						output = this->get_parent_name(struct_template.parent, struct_template.sourceID, context);
						output += '.';
					}

					const Source& struct_template_source = context.getSourceManager()[struct_template.sourceID];

					output += struct_template_source.getTokenBuffer()[struct_template.identTokenID].getString();
					output += '.';

				}else if constexpr(std::is_same<ParentIDType, sema::FuncID>()){
					output = this->get_func_name(parent_id, context);
					output += '.';

				}else if constexpr(std::is_same<ParentIDType, EncapsulatingSymbolID::InterfaceImplInfo>()){
					output = this->printType(BaseType::ID(parent_id.interfaceID), context);
					output += std::format(".impl_{}.", parent_id.targetTypeID.get());

				}else{
					static_assert(false, "Unknown encapsulating symbol");
				}
			});

		}else{
			if(source_id.is<Source::ID>()){
				const Source& parent_source = context.getSourceManager()[source_id.as<Source::ID>()];
				const std::optional<std::string_view> module_name = parent_source.getModuleName();

				if(module_name.has_value()){
					output = *module_name;

				}else{
					const Source::Package& parent_package =
						context.getSourceManager().getPackage(parent_source.getPackageID());

					output = parent_package.name;
				}

				output += ".";

			}else if(source_id.is<BuiltinModule::ID>()){
				switch(source_id.as<BuiltinModule::ID>()){
					break; case BuiltinModule::ID::PTHR:    output = "@pthr.";
					break; case BuiltinModule::ID::BUILD:   output = "@build.";
					break; case BuiltinModule::ID::CONFIG:  output = "@config.";
					break; case BuiltinModule::ID::OPTIONS: evo::debugFatalBreak("Invalid module to have as parent");
				}

			}else{
				evo::debugAssert(source_id.is<CFamilySource::ID>(), "Unknown source ID");

				const CFamilySource& c_family_source = context.getSourceManager()[source_id.as<CFamilySource::ID>()];

				if(c_family_source.isCPP()){
					output += "{CPP}.";
				}else{
					output += "{C}.";
				}
			}
		}

		return output;
	}


	auto TypeManager::get_func_name(sema::FuncID sema_func_id, const Context& context) const -> std::string {
		const sema::Func& sema_func = context.getSemaBuffer().getFunc(sema_func_id);

		auto output = this->get_parent_name(sema_func.parent, sema_func.sourceID, context);
		output += sema_func.getName(context.getSourceManager());

		return output;
	}



	//////////////////////////////////////////////////////////////////////
	// function

	auto TypeManager::getFunction(BaseType::Function::ID id) const -> const BaseType::Function& {
		const auto lock = std::scoped_lock(this->functions_lock);
		return this->functions[id];
	}

	auto TypeManager::getFunction(BaseType::Function::ID id) -> BaseType::Function& {
		const auto lock = std::scoped_lock(this->functions_lock);
		return this->functions[id];
	}

	auto TypeManager::getOrCreateFunction(BaseType::Function&& lookup_type) -> BaseType::ID {
		const auto lock = std::scoped_lock(this->functions_lock);

		for(uint32_t i = 0; i < this->functions.size(); i+=1){
			if(this->functions[BaseType::Function::ID(i)] == lookup_type){
				return BaseType::ID(BaseType::Kind::FUNCTION, i);
			}
		}

		const BaseType::Function::ID new_function = this->functions.emplace_back(lookup_type);
		return BaseType::ID(BaseType::Kind::FUNCTION, new_function.get());
	}


	//////////////////////////////////////////////////////////////////////
	// array

	auto TypeManager::getArray(BaseType::Array::ID id) const -> const BaseType::Array& {
		const auto lock = std::scoped_lock(this->arrays_lock);
		return this->arrays[id];
	}

	auto TypeManager::getOrCreateArray(BaseType::Array&& lookup_type) -> BaseType::ID {
		const auto lock = std::scoped_lock(this->arrays_lock);

		for(uint32_t i = 0; i < this->arrays.size(); i+=1){
			if(this->arrays[BaseType::Array::ID(i)] == lookup_type){
				return BaseType::ID(BaseType::Kind::ARRAY, i);
			}
		}

		const BaseType::Array::ID new_array = this->arrays.emplace_back(lookup_type);
		return BaseType::ID(BaseType::Kind::ARRAY, new_array.get());
	}


	//////////////////////////////////////////////////////////////////////
	// array deducer

	auto TypeManager::getArrayDeducer(BaseType::ArrayDeducer::ID id) const -> const BaseType::ArrayDeducer& {
		const auto lock = std::scoped_lock(this->array_deducers_lock);
		return this->array_deducers[id];
	}

	auto TypeManager::getOrCreateArrayDeducer(BaseType::ArrayDeducer&& lookup_type) -> BaseType::ID {
		const auto lock = std::scoped_lock(this->array_deducers_lock);

		for(uint32_t i = 0; i < this->array_deducers.size(); i+=1){
			if(this->array_deducers[BaseType::ArrayDeducer::ID(i)] == lookup_type){
				return BaseType::ID(BaseType::Kind::ARRAY_DEDUCER, i);
			}
		}

		const BaseType::ArrayDeducer::ID new_array_deducer = this->array_deducers.emplace_back(lookup_type);
		return BaseType::ID(BaseType::Kind::ARRAY_DEDUCER, new_array_deducer.get());
	}


	//////////////////////////////////////////////////////////////////////
	// array ref

	auto TypeManager::getArrayRef(BaseType::ArrayRef::ID id) const -> const BaseType::ArrayRef& {
		const auto lock = std::scoped_lock(this->array_refs_lock);
		return this->array_refs[id];
	}

	auto TypeManager::getOrCreateArrayRef(BaseType::ArrayRef&& lookup_type) -> BaseType::ID {
		const auto lock = std::scoped_lock(this->array_refs_lock);

		for(uint32_t i = 0; i < this->array_refs.size(); i+=1){
			if(this->array_refs[BaseType::ArrayRef::ID(i)] == lookup_type){
				return BaseType::ID(BaseType::Kind::ARRAY_REF, i);
			}
		}

		const BaseType::ArrayRef::ID new_array_ref = this->array_refs.emplace_back(lookup_type);
		return BaseType::ID(BaseType::Kind::ARRAY_REF, new_array_ref.get());
	}


	//////////////////////////////////////////////////////////////////////
	// array ref deducer

	auto TypeManager::getArrayRefDeducer(BaseType::ArrayRefDeducer::ID id) const -> const BaseType::ArrayRefDeducer& {
		const auto lock = std::scoped_lock(this->array_ref_deducers_lock);
		return this->array_ref_deducers[id];
	}

	auto TypeManager::getOrCreateArrayRefDeducer(BaseType::ArrayRefDeducer&& lookup_type) -> BaseType::ID {
		const auto lock = std::scoped_lock(this->array_ref_deducers_lock);

		for(uint32_t i = 0; i < this->array_ref_deducers.size(); i+=1){
			if(this->array_ref_deducers[BaseType::ArrayRefDeducer::ID(i)] == lookup_type){
				return BaseType::ID(BaseType::Kind::ARRAY_REF_DEDUCER, i);
			}
		}

		const BaseType::ArrayRefDeducer::ID new_array_ref_deducer = this->array_ref_deducers.emplace_back(lookup_type);
		return BaseType::ID(BaseType::Kind::ARRAY_REF_DEDUCER, new_array_ref_deducer.get());
	}


	//////////////////////////////////////////////////////////////////////
	// primitive

	auto TypeManager::getPrimitive(BaseType::Primitive::ID id) const -> const BaseType::Primitive& {
		const auto lock = std::scoped_lock(this->primitives_lock);
		return this->primitives[id];
	}

	auto TypeManager::getOrCreatePrimitiveBaseType(Token::Kind kind) -> BaseType::ID {
		return this->get_or_create_primitive_base_type_impl(BaseType::Primitive(kind));
	}

	auto TypeManager::getOrCreatePrimitiveBaseType(Token::Kind kind, uint32_t bit_width) -> BaseType::ID {
		return this->get_or_create_primitive_base_type_impl(BaseType::Primitive(kind, bit_width));
	}

	auto TypeManager::get_or_create_primitive_base_type_impl(const BaseType::Primitive& lookup_type) -> BaseType::ID {
		const auto lock = std::scoped_lock(this->primitives_lock);

		for(uint32_t i = 0; i < this->primitives.size(); i+=1){
			if(this->primitives[BaseType::Primitive::ID(i)] == lookup_type){
				return BaseType::ID(BaseType::Kind::PRIMITIVE, i);
			}
		}

		const BaseType::Primitive::ID new_primitive = this->primitives.emplace_back(lookup_type);
		return BaseType::ID(BaseType::Kind::PRIMITIVE, new_primitive.get());
	}


	//////////////////////////////////////////////////////////////////////
	// aliases

	auto TypeManager::getAlias(BaseType::Alias::ID id) const -> const BaseType::Alias& {
		const auto lock = std::scoped_lock(this->aliases_lock);
		return this->aliases[id];
	}

	auto TypeManager::getAlias(BaseType::Alias::ID id) -> BaseType::Alias& {
		const auto lock = std::scoped_lock(this->aliases_lock);
		return this->aliases[id];
	}


	auto TypeManager::createAlias(BaseType::Alias&& new_type) -> BaseType::ID {
		this->aliases_lock.lock();

		const BaseType::Alias::ID new_alias = this->aliases.emplace_back(
			new_type.sourceID, new_type.name, new_type.parent, new_type.aliasedType, new_type.isPrivate
		);

		this->aliases_lock.unlock();

		return BaseType::ID(BaseType::Kind::ALIAS, new_alias.get());
	}


	//////////////////////////////////////////////////////////////////////
	// distinct aliases

	auto TypeManager::getDistinctAlias(BaseType::DistinctAlias::ID id) const -> const BaseType::DistinctAlias& {
		const auto lock = std::scoped_lock(this->distinct_aliases_lock);
		return this->distinct_aliases[id];
	}

	auto TypeManager::getDistinctAlias(BaseType::DistinctAlias::ID id) -> BaseType::DistinctAlias& {
		const auto lock = std::scoped_lock(this->distinct_aliases_lock);
		return this->distinct_aliases[id];
	}


	auto TypeManager::createDistinctAlias(BaseType::DistinctAlias&& new_type) -> BaseType::ID {
		this->distinct_aliases_lock.lock();

		const BaseType::DistinctAlias::ID new_distinct_alias = this->distinct_aliases.emplace_back(
			new_type.sourceID, new_type.name, new_type.parent, new_type.underlyingType, new_type.isPrivate
		);

		this->distinct_aliases_lock.unlock();

		return BaseType::ID(BaseType::Kind::DISTINCT_ALIAS, new_distinct_alias.get());
	}



	//////////////////////////////////////////////////////////////////////
	// template aliases

	auto TypeManager::getAliasTemplate(BaseType::AliasTemplate::ID id) const -> const BaseType::AliasTemplate& {
		const auto lock = std::scoped_lock(this->alias_templates_lock);
		return this->alias_templates[id];
	}

	auto TypeManager::getAliasTemplate(BaseType::AliasTemplate::ID id) -> BaseType::AliasTemplate& {
		const auto lock = std::scoped_lock(this->alias_templates_lock);
		return this->alias_templates[id];
	}


	auto TypeManager::createAliasTemplate(BaseType::AliasTemplate&& new_type) -> BaseType::ID {
		this->alias_templates_lock.lock();

		const BaseType::AliasTemplate::ID new_alias_template = this->alias_templates.emplace_back(
			new_type.sourceID,
			new_type.name,
			new_type.parent,
			std::move(new_type.params),
			new_type.minNumTemplateArgs
		);

		this->alias_templates_lock.unlock();

		return BaseType::ID(BaseType::Kind::ALIAS_TEMPLATE, new_alias_template.get());
	}


	//////////////////////////////////////////////////////////////////////
	// template alias deducers

	auto TypeManager::getAliasTemplateDeducer(BaseType::AliasTemplateDeducer::ID id) const
	-> const BaseType::AliasTemplateDeducer& {
		const auto lock = std::scoped_lock(this->alias_template_deducers_lock);
		return this->alias_template_deducers[id];
	}


	auto TypeManager::createAliasTemplateDeducer(BaseType::AliasTemplateDeducer&& new_type) -> BaseType::ID {
		this->alias_template_deducers_lock.lock();

		const BaseType::AliasTemplateDeducer::ID new_struct =
			this->alias_template_deducers.emplace_back(std::move(new_type));

		this->alias_template_deducers_lock.unlock();

		return BaseType::ID(BaseType::Kind::ALIAS_TEMPLATE_DEDUCER, new_struct.get());
	}



	//////////////////////////////////////////////////////////////////////
	// structs

	auto TypeManager::getStruct(BaseType::Struct::ID id) const -> const BaseType::Struct& {
		const auto lock = std::scoped_lock(this->structs_lock);
		return this->structs[id];
	}


	auto TypeManager::getStruct(BaseType::Struct::ID id) -> BaseType::Struct& {
		const auto lock = std::scoped_lock(this->structs_lock);
		return this->structs[id];
	}


	auto TypeManager::createStruct(BaseType::Struct&& new_type) -> BaseType::ID {
		this->structs_lock.lock();

		const BaseType::Struct::ID new_struct = this->structs.emplace_back(
			new_type.sourceID,
			new_type.name,
			new_type.parent,
			new_type.templateID,
			new_type.instantiation,
			std::move(new_type.memberVars),
			std::move(new_type.memberVarsABI),
			new_type.namespacedMembers,
			new_type.scopeLevel,
			new_type.isPrivate,
			new_type.isOrdered,
			new_type.isPacked,
			new_type.alignment,
			new_type.defCompleted.load(std::memory_order::relaxed)
		);

		this->structs_lock.unlock();

		return BaseType::ID(BaseType::Kind::STRUCT, new_struct.get());
	}


	auto TypeManager::getNumStructs() const -> size_t {
		const auto lock = std::scoped_lock(this->structs_lock);
		return this->structs.size();
	}



	//////////////////////////////////////////////////////////////////////
	// struct templates

	auto TypeManager::getStructTemplate(BaseType::StructTemplate::ID id) const -> const BaseType::StructTemplate& {
		const auto lock = std::scoped_lock(this->struct_templates_lock);
		return this->struct_templates[id];
	}

	auto TypeManager::getStructTemplate(BaseType::StructTemplate::ID id) -> BaseType::StructTemplate& {
		const auto lock = std::scoped_lock(this->struct_templates_lock);
		return this->struct_templates[id];
	}



	auto TypeManager::createStructTemplate(BaseType::StructTemplate&& new_type) -> BaseType::ID {
		this->struct_templates_lock.lock();

		const BaseType::StructTemplate::ID new_struct = this->struct_templates.emplace_back(
			new_type.sourceID,
			new_type.identTokenID,
			new_type.parent,
			std::move(new_type.params),
			new_type.minNumTemplateArgs,
			new_type.namespacedMembers
		);

		this->struct_templates_lock.unlock();

		return BaseType::ID(BaseType::Kind::STRUCT_TEMPLATE, new_struct.get());
	}


	//////////////////////////////////////////////////////////////////////
	// struct template deducers

	auto TypeManager::getStructTemplateDeducer(BaseType::StructTemplateDeducer::ID id) const
	-> const BaseType::StructTemplateDeducer& {
		const auto lock = std::scoped_lock(this->struct_template_deducers_lock);
		return this->struct_template_deducers[id];
	}


	auto TypeManager::createStructTemplateDeducer(BaseType::StructTemplateDeducer&& new_type) -> BaseType::ID {
		this->struct_template_deducers_lock.lock();

		const BaseType::StructTemplateDeducer::ID new_struct =
			this->struct_template_deducers.emplace_back(std::move(new_type));

		this->struct_template_deducers_lock.unlock();

		return BaseType::ID(BaseType::Kind::STRUCT_TEMPLATE_DEDUCER, new_struct.get());
	}



	//////////////////////////////////////////////////////////////////////
	// union

	auto TypeManager::getUnion(BaseType::Union::ID id) const -> const BaseType::Union& {
		const auto lock = std::scoped_lock(this->unions_lock);
		return this->unions[id];
	}

	auto TypeManager::getUnion(BaseType::Union::ID id) -> BaseType::Union& {
		const auto lock = std::scoped_lock(this->unions_lock);
		return this->unions[id];
	}


	auto TypeManager::createUnion(BaseType::Union&& new_type) -> BaseType::ID {
		this->unions_lock.lock();

		const BaseType::Union::ID new_union = this->unions.emplace_back(
			new_type.sourceID,
			new_type.name,
			new_type.parent,
			std::move(new_type.fields),
			new_type.namespacedMembers,
			new_type.scopeLevel,
			new_type.isPrivate,
			new_type.isUntagged,
			new_type.isManualLifetime,
			new_type.defCompleted.load(std::memory_order::relaxed)
		);

		this->unions_lock.unlock();

		return BaseType::ID(BaseType::Kind::UNION, new_union.get());
	}


	auto TypeManager::getNumUnions() const -> size_t {
		const auto lock = std::scoped_lock(this->unions_lock);
		return this->unions.size();
	}


	//////////////////////////////////////////////////////////////////////
	// enum

	auto TypeManager::getEnum(BaseType::Enum::ID id) const -> const BaseType::Enum& {
		const auto lock = std::scoped_lock(this->enums_lock);
		return this->enums[id];
	}

	auto TypeManager::getEnum(BaseType::Enum::ID id) -> BaseType::Enum& {
		const auto lock = std::scoped_lock(this->enums_lock);
		return this->enums[id];
	}


	auto TypeManager::createEnum(BaseType::Enum&& new_type) -> BaseType::ID {
		this->enums_lock.lock();

		const BaseType::Enum::ID new_enum = this->enums.emplace_back(
			new_type.sourceID,
			new_type.name,
			new_type.parent,
			std::move(new_type.enumerators),
			new_type.underlyingTypeID,
			new_type.namespacedMembers,
			new_type.scopeLevel,
			new_type.isPrivate,
			new_type.defCompleted.load(std::memory_order::relaxed)
		);

		this->enums_lock.unlock();

		return BaseType::ID(BaseType::Kind::ENUM, new_enum.get());
	}

	auto TypeManager::getNumEnums() const -> size_t {
		const auto lock = std::scoped_lock(this->enums_lock);
		return this->enums.size();
	}


	//////////////////////////////////////////////////////////////////////
	// type deducer

	auto TypeManager::getTypeDeducer(BaseType::TypeDeducer::ID id) const -> const BaseType::TypeDeducer& {
		const auto lock = std::scoped_lock(this->type_deducers_lock);
		return this->type_deducers[id];
	}


	auto TypeManager::createTypeDeducer(BaseType::TypeDeducer&& new_type) -> BaseType::ID {
		const auto lock = std::scoped_lock(this->type_deducers_lock);

		const BaseType::TypeDeducer::ID new_type_deducer = this->type_deducers.emplace_back(std::move(new_type));
		return BaseType::ID(BaseType::Kind::TYPE_DEDUCER, new_type_deducer.get());
	}


	//////////////////////////////////////////////////////////////////////
	// interfaces

	auto TypeManager::getInterface(BaseType::Interface::ID id) const -> const BaseType::Interface& {
		const auto lock = std::scoped_lock(this->interfaces_lock);
		return this->interfaces[id];
	}

	auto TypeManager::getInterface(BaseType::Interface::ID id) -> BaseType::Interface& {
		const auto lock = std::scoped_lock(this->interfaces_lock);
		return this->interfaces[id];
	}


	auto TypeManager::createInterface(BaseType::Interface&& new_type) -> BaseType::ID {
		this->interfaces_lock.lock();

		const BaseType::Interface::ID new_interface = this->interfaces.emplace_back(
			new_type.sourceID,
			new_type.name,
			new_type.parent,
			new_type.symbolProcID,
			new_type.isPrivate,
			new_type.isPolymorphic
		);

		this->interfaces_lock.unlock();

		return BaseType::ID(BaseType::Kind::INTERFACE, new_interface.get());
	}


	auto TypeManager::getNumInterfaces() const -> size_t {
		const auto lock = std::scoped_lock(this->interfaces_lock);
		return this->interfaces.size();
	}


	auto TypeManager::createInterfaceImpl(
		const AST::InterfaceImpl& ast_node, std::optional<SymbolProcID> symbol_proc_id
	) -> BaseType::Interface::Impl& {
		return this->interface_impls[this->interface_impls.emplace_back(ast_node, symbol_proc_id)];
	}

	auto TypeManager::createInterfaceDeducerImpl(
		const TypeInfo::ID deducer_type_id, AST::Node ast_node, SymbolProcID symbol_proc_id
	) -> BaseType::Interface::DeducerImpl& {
		return this->interface_deducer_impls[
			this->interface_deducer_impls.emplace_back(deducer_type_id, ast_node, symbol_proc_id)
		];
	}



	//////////////////////////////////////////////////////////////////////
	// poly interface ref

	auto TypeManager::getPolyInterfaceRef(BaseType::PolyInterfaceRef::ID id) const
	-> const BaseType::PolyInterfaceRef& {
		const auto lock = std::scoped_lock(this->poly_interface_refs_lock);
		return this->poly_interface_refs[id];
	}


	auto TypeManager::getOrCreatePolyInterfaceRef(BaseType::PolyInterfaceRef&& lookup_type) -> BaseType::ID {
		const auto lock = std::scoped_lock(this->poly_interface_refs_lock);

		for(uint32_t i = 0; i < this->poly_interface_refs.size(); i+=1){
			if(this->poly_interface_refs[BaseType::PolyInterfaceRef::ID(i)] == lookup_type){
				return BaseType::ID(BaseType::Kind::POLY_INTERFACE_REF, i);
			}
		}

		const BaseType::PolyInterfaceRef::ID new_poly_interface_ref =
			this->poly_interface_refs.emplace_back(std::move(lookup_type));
		return BaseType::ID(BaseType::Kind::POLY_INTERFACE_REF, new_poly_interface_ref.get());
	}




	//////////////////////////////////////////////////////////////////////
	// interface map

	auto TypeManager::getInterfaceMap(BaseType::InterfaceMap::ID id) const -> const BaseType::InterfaceMap& {
		const auto lock = std::scoped_lock(this->interface_maps_lock);
		return this->interface_maps[id];
	}


	auto TypeManager::getOrCreateInterfaceMap(BaseType::InterfaceMap&& lookup_type)
	-> BaseType::ID {
		const auto lock = std::scoped_lock(this->interface_maps_lock);
		for(uint32_t i = 0; i < this->interface_maps.size(); i+=1){
			if(this->interface_maps[BaseType::InterfaceMap::ID(i)] == lookup_type){
				return BaseType::ID(BaseType::Kind::INTERFACE_MAP, i);
			}
		}

		const BaseType::InterfaceMap::ID new_instantiation = this->interface_maps.emplace_back(std::move(lookup_type));
		return BaseType::ID(BaseType::Kind::INTERFACE_MAP, new_instantiation.get());
	}



	//////////////////////////////////////////////////////////////////////
	// interface pointer map

	auto TypeManager::getInterfacePtrMap(BaseType::InterfacePtrMap::ID id) const -> const BaseType::InterfacePtrMap& {
		const auto lock = std::scoped_lock(this->interface_ptr_maps_lock);
		return this->interface_ptr_maps[id];
	}


	auto TypeManager::getOrCreateInterfacePtrMap(BaseType::InterfacePtrMap&& lookup_type)
	-> BaseType::ID {
		const auto lock = std::scoped_lock(this->interface_ptr_maps_lock);
		for(uint32_t i = 0; i < this->interface_ptr_maps.size(); i+=1){
			if(this->interface_ptr_maps[BaseType::InterfacePtrMap::ID(i)] == lookup_type){
				return BaseType::ID(BaseType::Kind::INTERFACE_PTR_MAP, i);
			}
		}

		const BaseType::InterfacePtrMap::ID new_instantiation =
			this->interface_ptr_maps.emplace_back(std::move(lookup_type));
		return BaseType::ID(BaseType::Kind::INTERFACE_PTR_MAP, new_instantiation.get());
	}




	//////////////////////////////////////////////////////////////////////
	// misc

	///////////////////////////////////
	// isTypeDeducer

	auto TypeManager::isTypeDeducer(TypeInfo::VoidableID id) const -> bool {
		if(id.isVoid()){ return false; }
		return this->isTypeDeducer(id.asTypeID());
	}

	auto TypeManager::isTypeDeducer(TypeInfo::ID id) const -> bool {
		return this->isTypeDeducer(this->getTypeInfo(id).baseTypeID());
	}

	auto TypeManager::isTypeDeducer(BaseType::ID id) const -> bool {
		switch(id.kind()){
			case BaseType::Kind::ARRAY_DEDUCER: {
				return true;
			} break;

			case BaseType::Kind::ARRAY_REF_DEDUCER: {
				return true;
			} break;

			case BaseType::Kind::ALIAS_TEMPLATE_DEDUCER: {
				return true;
			} break;

			case BaseType::Kind::STRUCT: {
				const BaseType::Struct& struct_type = this->getStruct(id.structID());

				if(struct_type.templateID.has_value() == false){ return false; }

				const BaseType::StructTemplate& struct_template =
					this->getStructTemplate(*struct_type.templateID);

				const evo::SmallVector<BaseType::StructTemplate::Arg> template_args =
					struct_template.getInstantiationArgs(struct_type.instantiation);

				for(const BaseType::StructTemplate::Arg& template_arg : template_args){
					if(template_arg.is<TypeInfo::VoidableID>() == false){ continue; }
					if(template_arg.as<TypeInfo::VoidableID>().isVoid()){ continue; }
					if(this->isTypeDeducer(template_arg.as<TypeInfo::VoidableID>().asTypeID()) == false){ continue; }
				}

				return false;
			} break;

			case BaseType::Kind::STRUCT_TEMPLATE_DEDUCER: {
				return true;
			} break;

			case BaseType::Kind::TYPE_DEDUCER: {
				return true;
			} break;

			case BaseType::Kind::POLY_INTERFACE_REF: {
				const BaseType::PolyInterfaceRef& poly_interface_ref_type =
					this->getPolyInterfaceRef(id.polyInterfaceRefID());

				return poly_interface_ref_type.interfaceID.is<BaseType::TypeDeducer::ID>();
			} break;

			case BaseType::Kind::INTERFACE_MAP: {
				const BaseType::InterfaceMap& interface_map_type = this->getInterfaceMap(id.interfaceMapID());
				if(interface_map_type.interfaceID.is<BaseType::TypeDeducer::ID>()){ return true; }
				return this->isTypeDeducer(interface_map_type.underlyingTypeID);
			} break;

			case BaseType::Kind::INTERFACE_PTR_MAP: {
				const BaseType::InterfacePtrMap& interface_ptr_map_type =
					this->getInterfacePtrMap(id.interfacePtrMapID());

				if(this->isTypeDeducer(interface_ptr_map_type.targetTypeID)){ return true; }
				return interface_ptr_map_type.interfaceID.is<BaseType::TypeDeducer::ID>();
			} break;

			default: {
				return false;
			} break;
		}
	}



	//////////////////////////////////////////////////////////////////////
	// type traits


	auto TypeManager::isComplete(TypeInfo::VoidableID id) const -> bool {
		if(id.isVoid()){ return true; }
		return this->isComplete(id.asTypeID());
	}

	auto TypeManager::isComplete(TypeInfo::ID id) const -> bool {
		return this->isComplete(this->getTypeInfo(id).baseTypeID());
	}

	auto TypeManager::isComplete(BaseType::ID id) -> bool {
		switch(id.kind()){
			case BaseType::Kind::DUMMY:                   evo::debugFatalBreak("Invalid type");
			case BaseType::Kind::PRIMITIVE:               return true;
			case BaseType::Kind::FUNCTION:                return true;
			case BaseType::Kind::ARRAY:                   return true;
			case BaseType::Kind::ARRAY_DEDUCER:           return false;
			case BaseType::Kind::ARRAY_REF:               return true;
			case BaseType::Kind::ARRAY_REF_DEDUCER:       return false;
			case BaseType::Kind::ALIAS:                   return true;
			case BaseType::Kind::DISTINCT_ALIAS:          return true;
			case BaseType::Kind::ALIAS_TEMPLATE:          return false;
			case BaseType::Kind::ALIAS_TEMPLATE_DEDUCER:  return false;
			case BaseType::Kind::STRUCT:                  return true;
			case BaseType::Kind::STRUCT_TEMPLATE:         return false;
			case BaseType::Kind::STRUCT_TEMPLATE_DEDUCER: return false;
			case BaseType::Kind::UNION:                   return true;
			case BaseType::Kind::ENUM:                    return true;
			case BaseType::Kind::TYPE_DEDUCER:            return false;
			case BaseType::Kind::INTERFACE:               return true;
			case BaseType::Kind::POLY_INTERFACE_REF:      return true;
			case BaseType::Kind::INTERFACE_MAP:           return true;
			case BaseType::Kind::INTERFACE_PTR_MAP:       return true;
		}

		evo::unreachable();
	}




	auto TypeManager::numBytes(TypeInfo::ID id, bool include_end_padding) const -> size_t {
		const TypeInfo& type_info = this->getTypeInfo(id);
		if(type_info.qualifiers().empty()){ return this->numBytes(type_info.baseTypeID(), include_end_padding); }

		if(type_info.qualifiers().back().isPtr){
			return this->numBytesOfPtr();

		}else{
			const size_t num_bytes = this->numBytes(type_info.baseTypeID(), false) + 1;

			if(include_end_padding){
				return core::ceilToPowOf2Multiple(num_bytes, this->alignmentOf(id));
			}else{
				return num_bytes;
			} 
		}
	}


	auto TypeManager::numBytes(BaseType::ID id, bool include_end_padding) const -> uint64_t {
		switch(id.kind()){
			case BaseType::Kind::DUMMY: evo::debugFatalBreak("Dummy type should not be used");

			case BaseType::Kind::PRIMITIVE: {
				const BaseType::Primitive& primitive = this->getPrimitive(id.primitiveID());

				switch(primitive.kind()){
					case Token::Kind::TYPE_INT: case Token::Kind::TYPE_UINT:
						return this->numBytesOfGeneralRegister();

					case Token::Kind::TYPE_ISIZE: case Token::Kind::TYPE_USIZE:
						return this->numBytesOfPtr();

					case Token::Kind::TYPE_I_N: case Token::Kind::TYPE_UI_N: {
						if(include_end_padding){
							if(primitive.bitWidth() <= 8){
								return 1;

							}else if(primitive.bitWidth() <= 16){
								return 2;

							}else if(primitive.bitWidth() <= 32){
								return 4;

							}else{
								return core::ceilToPowOf2Multiple(primitive.bitWidth(), 64) / 8;
							}
						}else{
							return core::ceilToPowOf2Multiple(primitive.bitWidth(), 8) / 8;
						}
					}

					case Token::Kind::TYPE_F16:    return 2;
					case Token::Kind::TYPE_F32:    return 4;
					case Token::Kind::TYPE_F64:    return 8;
					case Token::Kind::TYPE_F80:    return 16;
					case Token::Kind::TYPE_F128:   return 16;
					case Token::Kind::TYPE_BYTE:   return 1;
					case Token::Kind::TYPE_BOOL:   return 1;
					case Token::Kind::TYPE_BOOL32: return 4;
					case Token::Kind::TYPE_CHAR:   return 1;
					case Token::Kind::TYPE_RAWPTR: return this->numBytesOfPtr();
					case Token::Kind::TYPE_TYPEID: return 4;

					// https://en.cppreference.com/w/cpp/language/types
					case Token::Kind::TYPE_C_WCHAR:
						return this->getTarget().platform == core::Target::Platform::WINDOWS ? 2 : 4;

					case Token::Kind::TYPE_C_SHORT: case Token::Kind::TYPE_C_USHORT:
					    return 2;

					case Token::Kind::TYPE_C_INT: case Token::Kind::TYPE_C_UINT:
						return 4;

					case Token::Kind::TYPE_C_LONG: case Token::Kind::TYPE_C_ULONG:
						return this->getTarget().platform == core::Target::Platform::LINUX ? 8 : 4;

					case Token::Kind::TYPE_C_LONG_LONG: case Token::Kind::TYPE_C_ULONG_LONG:
						return 8;

					case Token::Kind::TYPE_C_LONG_DOUBLE:
						return this->getTarget().platform == core::Target::Platform::WINDOWS ? 8 : 16;

					default: evo::debugFatalBreak("Unknown or unsupported built-in type");
				}
			} break;

			case BaseType::Kind::FUNCTION: {
				return this->numBytesOfPtr();
			} break;

			case BaseType::Kind::ARRAY: {
				const BaseType::Array& array = this->getArray(id.arrayID());
				const uint64_t elem_size = this->numBytes(array.elementTypeID);

				if(array.terminator.has_value()){ return elem_size * (array.dimensions.back() + 1); }

				uint64_t output = elem_size;
				for(uint64_t dimension : array.dimensions){
					output *= dimension;
				}
				return output;
			} break;

			case BaseType::Kind::ARRAY_DEDUCER: {
				evo::debugFatalBreak("Cannot get size of array deducer");
			} break;

			case BaseType::Kind::ARRAY_REF: {
				const BaseType::ArrayRef& arr_ref = this->getArrayRef(id.arrayRefID());

				unsigned num_words = 1;
				for(const BaseType::ArrayRef::Dimension& dimension : arr_ref.dimensions){
					if(dimension.isPtr()){ num_words += 1; }
				}

				return this->numBytesOfPtr() * num_words;
			} break;

			case BaseType::Kind::ARRAY_REF_DEDUCER: {
				evo::debugFatalBreak("Cannot get size of array ref deducer");
			} break;

			case BaseType::Kind::ALIAS: {
				const BaseType::Alias& alias = this->getAlias(id.aliasID());
				return this->numBytes(alias.aliasedType, include_end_padding);
			} break;

			case BaseType::Kind::DISTINCT_ALIAS: {
				const BaseType::DistinctAlias& distinct_alias = this->getDistinctAlias(id.distinctAliasID());
				return this->numBytes(distinct_alias.underlyingType, include_end_padding);
			} break;

			case BaseType::Kind::ALIAS_TEMPLATE: {
				evo::debugFatalBreak("Cannot get size of Template Alias");
			} break;

			case BaseType::Kind::ALIAS_TEMPLATE_DEDUCER: {
				evo::debugFatalBreak("Cannot get size of Template Alias Deducer");
			} break;

			case BaseType::Kind::STRUCT: {
				const BaseType::Struct& struct_type = this->getStruct(id.structID());
				
				size_t num_bytes = 0;
				size_t alignment = 1;
				for(const BaseType::Struct::MemberVar& member_var : struct_type.memberVars){
					if(struct_type.isPacked == false){
						const size_t member_alignment = this->alignmentOf(member_var.typeID);
						alignment = std::max(alignment, member_alignment);
						num_bytes = core::ceilToPowOf2Multiple(num_bytes, member_alignment);

						num_bytes += this->numBytes(member_var.typeID);
					}else{
						num_bytes += this->numBytes(member_var.typeID, false);
					}
				}


				num_bytes = std::max(num_bytes, size_t(1));

				if(struct_type.isPacked || include_end_padding == false){
					return num_bytes;
				}

				return core::ceilToPowOf2Multiple(num_bytes, alignment);
			} break;

			case BaseType::Kind::STRUCT_TEMPLATE: {
				evo::debugFatalBreak("Cannot get size of Struct Template");
			} break;

			case BaseType::Kind::STRUCT_TEMPLATE_DEDUCER: {
				evo::debugFatalBreak("Cannot get size of Struct Template Deducer");
			} break;

			case BaseType::Kind::UNION: {
				const BaseType::Union& union_type = this->getUnion(id.unionID());

				size_t num_bytes = 1;
				size_t max_field_alignent = 1;
				for(const BaseType::Union::Field& union_field : union_type.fields){
					if(union_field.typeID.isVoid()){ continue; }
					num_bytes = std::max(
						num_bytes, this->numBytes(union_field.typeID.asTypeID(), include_end_padding)
					);

					if(include_end_padding){
						max_field_alignent =
							std::max(max_field_alignent, this->alignmentOf(union_field.typeID.asTypeID()));
					}
				}

				if(union_type.isUntagged){
					if(include_end_padding){
						num_bytes = core::ceilToPowOf2Multiple(num_bytes, max_field_alignent);
					}

					return num_bytes;
				}

				const size_t num_tag_bits = core::ceilToPowOf2Multiple(std::bit_width(union_type.fields.size() - 1), 8);
				const size_t num_tag_bytes = num_tag_bits / 8;

				const size_t alignment = 
					std::max(max_field_alignent, std::min(num_tag_bytes, this->maxAlignmentOfPrimitive()));
				
				num_bytes = core::ceilToPowOf2Multiple(num_bytes, alignment);
				num_bytes += num_tag_bytes;

				if(include_end_padding){
					num_bytes = core::ceilToPowOf2Multiple(num_bytes, alignment);
				}
				
				return num_bytes;
			} break;

			case BaseType::Kind::ENUM: {
				const BaseType::Enum& enum_info = this->getEnum(id.enumID());
				return this->numBytes(BaseType::ID(enum_info.underlyingTypeID), include_end_padding);
			} break;

			case BaseType::Kind::TYPE_DEDUCER: {
				evo::debugFatalBreak("Cannot get size of type deducer");
			} break;

			case BaseType::Kind::INTERFACE: {
				evo::debugFatalBreak("Cannot get size of interface");
			} break;

			case BaseType::Kind::POLY_INTERFACE_REF: {
				evo::debugAssert(this->isTypeDeducer(id) == false, "Cannot get size of type deducer");

				return this->numBytesOfPtr() * 2;
			} break;

			case BaseType::Kind::INTERFACE_MAP: {
				evo::debugAssert(this->isTypeDeducer(id) == false, "Cannot get size of type deducer");

				const BaseType::InterfaceMap& interface_map_info = this->getInterfaceMap(id.interfaceMapID());
				return this->numBytes(interface_map_info.underlyingTypeID, true);
			} break;

			case BaseType::Kind::INTERFACE_PTR_MAP: {
				evo::debugAssert(this->isTypeDeducer(id) == false, "Cannot get size of type deducer");

				const BaseType::InterfacePtrMap& interface_ptr_map_info =
					this->getInterfacePtrMap(id.interfacePtrMapID());

				if(interface_ptr_map_info.isPolymorphic){
					return this->numBytesOfPtr() * 2;
				}else{
					return this->numBytesOfPtr();
				}
			} break;
		}

		evo::debugFatalBreak("Unknown or unsupported base-type kind");
	}

	auto TypeManager::numBytesOfPtr() const -> uint64_t {
		return this->getTarget().numBytesOfPtr();
	}

	auto TypeManager::numBytesOfGeneralRegister() const -> uint64_t {
		return this->getTarget().numBytesOfGeneralRegister();
	}



	///////////////////////////////////
	// numBits

	auto TypeManager::numBits(TypeInfo::ID id, bool include_end_padding) const -> size_t {
		const TypeInfo& type_info = this->getTypeInfo(id);
		if(type_info.qualifiers().empty()){ return this->numBits(type_info.baseTypeID(), include_end_padding); }

		if(type_info.qualifiers().back().isPtr){
			return this->numBitsOfPtr();
		}else{
			const size_t num_bits = this->numBytes(type_info.baseTypeID(), false) * 8 + 1;

			if(include_end_padding){
				return core::ceilToPowOf2Multiple(num_bits, this->alignmentOf(id));
			}else{
				return num_bits;
			}
		}
	}


	auto TypeManager::numBits(BaseType::ID id, bool include_end_padding) const -> uint64_t {
		switch(id.kind()){
			case BaseType::Kind::DUMMY: evo::debugFatalBreak("Dummy type should not be used");

			case BaseType::Kind::PRIMITIVE: {
				const BaseType::Primitive& primitive = this->getPrimitive(id.primitiveID());

				switch(primitive.kind()){
					case Token::Kind::TYPE_INT: case Token::Kind::TYPE_UINT:
						return this->numBitsOfGeneralRegister();

					case Token::Kind::TYPE_ISIZE: case Token::Kind::TYPE_USIZE:
						return this->numBitsOfPtr();

					case Token::Kind::TYPE_I_N: case Token::Kind::TYPE_UI_N: {
						if(include_end_padding){
							return core::ceilToPowOf2Multiple(primitive.bitWidth(), this->alignmentOf(id) * 8);
						}else{
							return primitive.bitWidth();
						}
					} break;

					case Token::Kind::TYPE_F16:    return 16;
					case Token::Kind::TYPE_F32:    return 32;
					case Token::Kind::TYPE_F64:    return 64;
					case Token::Kind::TYPE_F80:    return include_end_padding ? 128 : 80;
					case Token::Kind::TYPE_F128:   return 128;
					case Token::Kind::TYPE_BYTE:   return 8;
					case Token::Kind::TYPE_BOOL:   return 1;
					case Token::Kind::TYPE_BOOL32: return 32;
					case Token::Kind::TYPE_CHAR:   return 8;
					case Token::Kind::TYPE_RAWPTR: return this->numBitsOfPtr();
					case Token::Kind::TYPE_TYPEID: return 32;

					// https://en.cppreference.com/w/cpp/language/types
					case Token::Kind::TYPE_C_WCHAR:
						return this->getTarget().platform == core::Target::Platform::WINDOWS ? 16 : 32;

					case Token::Kind::TYPE_C_SHORT: case Token::Kind::TYPE_C_USHORT:
					    return 16;

					case Token::Kind::TYPE_C_INT: case Token::Kind::TYPE_C_UINT:
						return 32;

					case Token::Kind::TYPE_C_LONG: case Token::Kind::TYPE_C_ULONG:
						return this->getTarget().platform == core::Target::Platform::LINUX ? 64 : 32;

					case Token::Kind::TYPE_C_LONG_LONG: case Token::Kind::TYPE_C_ULONG_LONG:
						return 64;

					case Token::Kind::TYPE_C_LONG_DOUBLE: {
						if(this->getTarget().platform == core::Target::Platform::WINDOWS){
							return 64;
						}
						
						return this->getTarget().architecture == core::Target::Architecture::X86_64 ? 80 : 128;
					} break;

					default: evo::debugFatalBreak("Unknown or unsupported built-in type");
				}
			} break;

			case BaseType::Kind::FUNCTION: {
				return this->numBitsOfPtr();
			} break;

			case BaseType::Kind::ARRAY: {
				return this->numBytes(id) * 8;
			} break;

			case BaseType::Kind::ARRAY_DEDUCER: {
				evo::debugFatalBreak("Cannot get size of array deducer");
			} break;

			case BaseType::Kind::ARRAY_REF: {
				const BaseType::ArrayRef& arr_ref = this->getArrayRef(id.arrayRefID());

				unsigned num_words = 1;
				for(const BaseType::ArrayRef::Dimension& dimension : arr_ref.dimensions){
					if(dimension.isPtr()){ num_words += 1; }
				}

				return this->numBitsOfPtr() * num_words;
			} break;

			case BaseType::Kind::ARRAY_REF_DEDUCER: {
				evo::debugFatalBreak("Cannot get size of array ref deducer");
			} break;

			case BaseType::Kind::ALIAS: {
				const BaseType::Alias& alias = this->getAlias(id.aliasID());
				return this->numBits(alias.aliasedType, include_end_padding);
			} break;

			case BaseType::Kind::DISTINCT_ALIAS: {
				const BaseType::DistinctAlias& distinct_alias = this->getDistinctAlias(id.distinctAliasID());
				return this->numBits(distinct_alias.underlyingType, include_end_padding);
			} break;

			case BaseType::Kind::ALIAS_TEMPLATE: {
				evo::debugFatalBreak("Cannot get size of Template Alias");
			} break;

			case BaseType::Kind::ALIAS_TEMPLATE_DEDUCER: {
				evo::debugFatalBreak("Cannot get size of Template Alias Deducer");
			} break;

			case BaseType::Kind::STRUCT: {
				return this->numBytes(id, include_end_padding) * 8;
			} break;

			case BaseType::Kind::STRUCT_TEMPLATE: {
				evo::debugAssert("Cannot get size of Struct Template");
			} break;

			case BaseType::Kind::STRUCT_TEMPLATE_DEDUCER: {
				evo::debugAssert("Cannot get size of Struct Template Deducer");
			} break;

			case BaseType::Kind::UNION: {
				return this->numBytes(id, include_end_padding) * 8;
			} break;

			case BaseType::Kind::ENUM: {
				const BaseType::Enum& enum_info = this->getEnum(id.enumID());
				return this->numBits(BaseType::ID(enum_info.underlyingTypeID), include_end_padding);
			} break;

			case BaseType::Kind::TYPE_DEDUCER: {
				evo::debugAssert("Cannot get size of type deducer");
			} break;

			case BaseType::Kind::INTERFACE: {
				evo::debugAssert("Cannot get size of interface");
			} break;

			case BaseType::Kind::POLY_INTERFACE_REF: {
				evo::debugAssert(this->isTypeDeducer(id) == false, "Cannot get size of type deducer");

				return this->numBitsOfPtr() * 2;
			} break;

			case BaseType::Kind::INTERFACE_MAP: {
				evo::debugAssert(this->isTypeDeducer(id) == false, "Cannot get size of type deducer");

				const BaseType::InterfaceMap& interface_map_info = this->getInterfaceMap(id.interfaceMapID());
				return this->numBits(interface_map_info.underlyingTypeID, include_end_padding);
			} break;

			case BaseType::Kind::INTERFACE_PTR_MAP: {
				evo::debugAssert(this->isTypeDeducer(id) == false, "Cannot get size of type deducer");

				const BaseType::InterfacePtrMap& interface_ptr_map_info =
					this->getInterfacePtrMap(id.interfacePtrMapID());

				if(interface_ptr_map_info.isPolymorphic){
					return this->numBitsOfPtr() * 2;
				}else{
					return this->numBitsOfPtr();
				}
			} break;
		}

		evo::debugFatalBreak("Unknown or unsupported base-type kind");
	}



	auto TypeManager::numBitsOfPtr() const -> uint64_t {
		return this->getTarget().numBitsOfPtr();
	}

	auto TypeManager::numBitsOfGeneralRegister() const -> uint64_t {
		return this->getTarget().numBitsOfGeneralRegister();
	}



	///////////////////////////////////
	// isTriviallySized

	auto TypeManager::isTriviallySized(TypeInfo::ID id) const -> bool {
		return this->numBytes(id) <= this->numBytesOfGeneralRegister();
	}

	auto TypeManager::isTriviallySized(BaseType::ID id) const -> bool {
		return this->numBytes(id) <= this->numBytesOfGeneralRegister();
	}


	auto TypeManager::isTriviallySizedOnNativePlatform(TypeInfo::ID id) const -> bool {
		return this->numBytes(id) <= core::Target::getNative().numBytesOfGeneralRegister();
	}

	auto TypeManager::isTriviallySizedOnNativePlatform(BaseType::ID id) const -> bool {
		return this->numBytes(id) <= core::Target::getNative().numBytesOfGeneralRegister();
	}



	///////////////////////////////////
	// isTriviallyParamReadable

	auto TypeManager::isTriviallyParamReadable(TypeInfo::ID id) const -> bool {
		return this->isTriviallySized(id) && this->isTriviallyCopyable(id);
	}

	auto TypeManager::isTriviallyParamReadable(BaseType::ID id) const -> bool {
		return this->isTriviallySized(id) && this->isTriviallyCopyable(id);
	}

	auto TypeManager::isTriviallyParamReadableOnNativePlatform(TypeInfo::ID id) const -> bool {
		return this->isTriviallySizedOnNativePlatform(id) && this->isTriviallyCopyable(id);
	}

	auto TypeManager::isTriviallyParamReadableOnNativePlatform(BaseType::ID id) const -> bool {
		return this->isTriviallySizedOnNativePlatform(id) && this->isTriviallyCopyable(id);
	}



	///////////////////////////////////
	// offsetOf

	auto TypeManager::offsetOf(BaseType::Struct::ID id, size_t member_index) const -> uint64_t {
		uint64_t size = 0;

		const BaseType::Struct& struct_type = this->getStruct(id);

		for(size_t i = 0; i < member_index; i+=1){
			const TypeInfo::ID member_type_id = struct_type.memberVarsABI[i]->typeID;
			size += this->numBytes(member_type_id);
			size = core::ceilToPowOf2Multiple(size, this->alignmentOf(member_type_id));
		}

		return size;
	}


	///////////////////////////////////
	// alignmentOf

	auto TypeManager::alignmentOf(TypeInfo::ID id) const -> uint64_t {
		const TypeInfo& type_info = this->getTypeInfo(id);

		if(type_info.isPointer()){
			return this->numBytesOfPtr();
		}

		return this->alignmentOf(type_info.baseTypeID());
	}


	auto TypeManager::alignmentOf(BaseType::ID id) const -> uint64_t {
		switch(id.kind()){
			case BaseType::Kind::DUMMY: evo::debugFatalBreak("Dummy type should not be used");

			case BaseType::Kind::PRIMITIVE: {
				const BaseType::Primitive& primitive = this->getPrimitive(id.primitiveID());

				switch(primitive.kind()){
					case Token::Kind::TYPE_INT: case Token::Kind::TYPE_UINT:
						return this->numBytesOfGeneralRegister();

					case Token::Kind::TYPE_ISIZE: case Token::Kind::TYPE_USIZE:
						return this->numBytesOfPtr();

					case Token::Kind::TYPE_I_N: case Token::Kind::TYPE_UI_N: {
						const size_t unpadded_num_bytes = core::ceilToPowOf2Multiple(primitive.bitWidth(), 8) / 8;
						return std::min<size_t>(std::bit_ceil(unpadded_num_bytes), this->maxAlignmentOfPrimitive());
					}

					case Token::Kind::TYPE_F16:    return 2;
					case Token::Kind::TYPE_F32:    return 4;
					case Token::Kind::TYPE_F64:    return 8;
					case Token::Kind::TYPE_F80:    return 16;
					case Token::Kind::TYPE_F128:   return 16;
					case Token::Kind::TYPE_BYTE:   return 1;
					case Token::Kind::TYPE_BOOL:   return 1;
					case Token::Kind::TYPE_BOOL32: return 4;
					case Token::Kind::TYPE_CHAR:   return 1;
					case Token::Kind::TYPE_RAWPTR: return this->numBytesOfPtr();
					case Token::Kind::TYPE_TYPEID: return 4;

					// https://en.cppreference.com/w/cpp/language/types
					case Token::Kind::TYPE_C_WCHAR:
						return this->getTarget().platform == core::Target::Platform::WINDOWS ? 2 : 4;

					case Token::Kind::TYPE_C_SHORT: case Token::Kind::TYPE_C_USHORT:
					    return 2;

					case Token::Kind::TYPE_C_INT: case Token::Kind::TYPE_C_UINT:
						return 4;

					case Token::Kind::TYPE_C_LONG: case Token::Kind::TYPE_C_ULONG:
						return this->getTarget().platform == core::Target::Platform::WINDOWS ? 4 : 8;

					case Token::Kind::TYPE_C_LONG_LONG: case Token::Kind::TYPE_C_ULONG_LONG:
						return 8;

					case Token::Kind::TYPE_C_LONG_DOUBLE:
						return this->getTarget().platform == core::Target::Platform::WINDOWS ? 8 : 16;

					default: evo::debugFatalBreak("Unknown or unsupported built-in type");
				}
			} break;

			case BaseType::Kind::FUNCTION: {
				return this->numBytesOfPtr();
			} break;

			case BaseType::Kind::ARRAY: {
				const BaseType::Array& array = this->getArray(id.arrayID());
				return this->alignmentOf(array.elementTypeID);
			} break;

			case BaseType::Kind::ARRAY_DEDUCER: {
				evo::debugFatalBreak("Cannot get alignment of array deducer");
			} break;

			case BaseType::Kind::ARRAY_REF: {
				return this->numBytesOfPtr();
			} break;

			case BaseType::Kind::ARRAY_REF_DEDUCER: {
				evo::debugFatalBreak("Cannot get alignment of array ref deducer");
			} break;

			case BaseType::Kind::ALIAS: {
				const BaseType::Alias& alias = this->getAlias(id.aliasID());
				return this->alignmentOf(alias.aliasedType);
			} break;

			case BaseType::Kind::DISTINCT_ALIAS: {
				const BaseType::DistinctAlias& distinct_alias = this->getDistinctAlias(id.distinctAliasID());
				return this->alignmentOf(distinct_alias.underlyingType);
			} break;

			case BaseType::Kind::ALIAS_TEMPLATE: {
				evo::debugFatalBreak("Cannot get alignment of template alias");
			} break;

			case BaseType::Kind::ALIAS_TEMPLATE_DEDUCER: {
				evo::debugFatalBreak("Cannot get alignment of template alias deducer");
			} break;

			case BaseType::Kind::STRUCT: {
				const BaseType::Struct& struct_type = this->getStruct(id.structID());

				if(struct_type.alignment.has_value()){ return *struct_type.alignment; }
				
				size_t max_align = 1;
				for(const BaseType::Struct::MemberVar& member_var : struct_type.memberVars){
					max_align = std::max(max_align, this->alignmentOf(member_var.typeID));
				}
				return max_align;
			} break;

			case BaseType::Kind::STRUCT_TEMPLATE: {
				evo::debugFatalBreak("Cannot get alignment of Struct Template");
			} break;

			case BaseType::Kind::STRUCT_TEMPLATE_DEDUCER: {
				evo::debugFatalBreak("Cannot get alignment of Struct Template Deducer");
			} break;

			case BaseType::Kind::UNION: {
				const BaseType::Union& union_info = this->getUnion(id.unionID());

				size_t max_align = 1;

				for(const BaseType::Union::Field& union_field : union_info.fields){
					if(union_field.typeID.isVoid()){ continue; }
					max_align = std::max(max_align, this->alignmentOf(union_field.typeID.asTypeID()));
				}

				return max_align;
			} break;

			case BaseType::Kind::ENUM: {
				const BaseType::Enum& enum_info = this->getEnum(id.enumID());
				return this->alignmentOf(BaseType::ID(enum_info.underlyingTypeID));
			} break;

			case BaseType::Kind::TYPE_DEDUCER: {
				evo::debugFatalBreak("Cannot get alignment of type deducer");
			} break;

			case BaseType::Kind::INTERFACE: {
				evo::debugFatalBreak("Cannot get alignment of interface");
			} break;

			case BaseType::Kind::POLY_INTERFACE_REF: {
				evo::debugAssert(this->isTypeDeducer(id) == false, "Cannot get size of type deducer");

				return this->numBytesOfPtr();
			} break;

			case BaseType::Kind::INTERFACE_MAP: {
				evo::debugAssert(this->isTypeDeducer(id) == false, "Cannot get size of type deducer");

				const BaseType::InterfaceMap& interface_map_info = this->getInterfaceMap(id.interfaceMapID());
				return this->alignmentOf(interface_map_info.underlyingTypeID);
			} break;

			case BaseType::Kind::INTERFACE_PTR_MAP: {
				evo::debugAssert(this->isTypeDeducer(id) == false, "Cannot get size of type deducer");

				return this->numBytesOfPtr();
			} break;
		}

		evo::debugFatalBreak("Unknown or unsupported base-type kind");
	}



	///////////////////////////////////
	// maxAlignmentOfPrimitive

	auto TypeManager::maxAlignmentOfPrimitive() const -> uint64_t {
		return this->getTarget().maxAlignmentOfPrimitive();
	}



	///////////////////////////////////
	// maxAtomicNumBytes

	auto TypeManager::maxAtomicNumBytes() const -> uint64_t {
		return this->getTarget().maxAtomicNumBytes();
	}


	auto TypeManager::maxAtomicNumBits() const -> uint64_t {
		return this->getTarget().maxAtomicNumBits();
	}




	///////////////////////////////////
	// default initializable

	auto TypeManager::isDefaultInitializable(TypeInfo::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::DEFAULT_NEW, SpecialMemberProp::AT_ALL>(id, nullptr);
	}

	auto TypeManager::isDefaultInitializable(BaseType::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::DEFAULT_NEW, SpecialMemberProp::AT_ALL>(id, nullptr);
	}


	auto TypeManager::isComptimeDefaultInitializable(TypeInfo::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::DEFAULT_NEW, SpecialMemberProp::COMPTIME>(id, nullptr);
	}

	auto TypeManager::isComptimeDefaultInitializable(BaseType::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::DEFAULT_NEW, SpecialMemberProp::COMPTIME>(id, nullptr);
	}


	auto TypeManager::isRuntimeDefaultInitializable(TypeInfo::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::DEFAULT_NEW, SpecialMemberProp::RUNTIME>(id, nullptr);
	}

	auto TypeManager::isRuntimeDefaultInitializable(BaseType::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::DEFAULT_NEW, SpecialMemberProp::RUNTIME>(id, nullptr);
	}


	auto TypeManager::isTriviallyDefaultInitializable(TypeInfo::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::DEFAULT_NEW, SpecialMemberProp::TRIVIAL>(id, nullptr);
	}
	auto TypeManager::isTriviallyDefaultInitializable(BaseType::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::DEFAULT_NEW, SpecialMemberProp::TRIVIAL>(id, nullptr);
	}


	auto TypeManager::isNoErrorDefaultInitializable(TypeInfo::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::DEFAULT_NEW, SpecialMemberProp::NO_ERROR>(id, nullptr);
	}
	auto TypeManager::isNoErrorDefaultInitializable(BaseType::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::DEFAULT_NEW, SpecialMemberProp::NO_ERROR>(id, nullptr);
	}


	auto TypeManager::isSafeDefaultInitializable(TypeInfo::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::DEFAULT_NEW, SpecialMemberProp::SAFE>(id, nullptr);
	}
	auto TypeManager::isSafeDefaultInitializable(BaseType::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::DEFAULT_NEW, SpecialMemberProp::SAFE>(id, nullptr);
	}



	///////////////////////////////////
	// deletable

	auto TypeManager::isTriviallyDeletable(TypeInfo::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::DELETE, SpecialMemberProp::TRIVIAL>(id, nullptr);
	}
	auto TypeManager::isTriviallyDeletable(BaseType::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::DELETE, SpecialMemberProp::TRIVIAL>(id, nullptr);
	}


	auto TypeManager::isComptimeDeletable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::DELETE, SpecialMemberProp::COMPTIME>(id, &sema_buffer);
	}
	auto TypeManager::isComptimeDeletable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::DELETE, SpecialMemberProp::COMPTIME>(id, &sema_buffer);
	}


	auto TypeManager::isRuntimeDeletable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::DELETE, SpecialMemberProp::RUNTIME>(id, &sema_buffer);
	}
	auto TypeManager::isRuntimeDeletable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::DELETE, SpecialMemberProp::RUNTIME>(id, &sema_buffer);
	}


	///////////////////////////////////
	// copyable

	auto TypeManager::isCopyable(TypeInfo::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::COPY, SpecialMemberProp::AT_ALL>(id, nullptr);
	}
	auto TypeManager::isCopyable(BaseType::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::COPY, SpecialMemberProp::AT_ALL>(id, nullptr);
	}


	auto TypeManager::isTriviallyCopyable(TypeInfo::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::COPY, SpecialMemberProp::TRIVIAL>(id, nullptr);
	}
	auto TypeManager::isTriviallyCopyable(BaseType::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::COPY, SpecialMemberProp::TRIVIAL>(id, nullptr);
	}


	auto TypeManager::isComptimeCopyable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COPY, SpecialMemberProp::COMPTIME>(id, &sema_buffer);
	}
	auto TypeManager::isComptimeCopyable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COPY, SpecialMemberProp::COMPTIME>(id, &sema_buffer);
	}


	auto TypeManager::isRuntimeCopyable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COPY, SpecialMemberProp::RUNTIME>(id, &sema_buffer);
	}
	auto TypeManager::isRuntimeCopyable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COPY, SpecialMemberProp::RUNTIME>(id, &sema_buffer);
	}


	auto TypeManager::isNoErrorCopyable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COPY, SpecialMemberProp::NO_ERROR>(id, &sema_buffer);
	}
	auto TypeManager::isNoErrorCopyable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COPY, SpecialMemberProp::NO_ERROR>(id, &sema_buffer);
	}


	auto TypeManager::isSafeCopyable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COPY, SpecialMemberProp::SAFE>(id, &sema_buffer);
	}
	auto TypeManager::isSafeCopyable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COPY, SpecialMemberProp::SAFE>(id, &sema_buffer);
	}



	///////////////////////////////////
	// movable

	auto TypeManager::isMovable(TypeInfo::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::MOVE, SpecialMemberProp::AT_ALL>(id, nullptr);
	}
	auto TypeManager::isMovable(BaseType::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::MOVE, SpecialMemberProp::AT_ALL>(id, nullptr);
	}


	auto TypeManager::isTriviallyMovable(TypeInfo::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::MOVE, SpecialMemberProp::TRIVIAL>(id, nullptr);
	}
	auto TypeManager::isTriviallyMovable(BaseType::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::MOVE, SpecialMemberProp::TRIVIAL>(id, nullptr);
	}


	auto TypeManager::isComptimeMovable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::MOVE, SpecialMemberProp::COMPTIME>(id, &sema_buffer);
	}
	auto TypeManager::isComptimeMovable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::MOVE, SpecialMemberProp::COMPTIME>(id, &sema_buffer);
	}


	auto TypeManager::isRuntimeMovable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::MOVE, SpecialMemberProp::RUNTIME>(id, &sema_buffer);
	}
	auto TypeManager::isRuntimeMovable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::MOVE, SpecialMemberProp::RUNTIME>(id, &sema_buffer);
	}


	auto TypeManager::isNoErrorMovable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::MOVE, SpecialMemberProp::NO_ERROR>(id, &sema_buffer);
	}
	auto TypeManager::isNoErrorMovable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::MOVE, SpecialMemberProp::NO_ERROR>(id, &sema_buffer);
	}


	auto TypeManager::isSafeMovable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::MOVE, SpecialMemberProp::SAFE>(id, &sema_buffer);
	}
	auto TypeManager::isSafeMovable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::MOVE, SpecialMemberProp::SAFE>(id, &sema_buffer);
	}



	///////////////////////////////////
	// forwardable


	auto TypeManager::isForwardable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		const bool is_copyable = this->isCopyable(id);
		const bool is_movable = this->isMovable(id);

		if(is_copyable){
			if(is_movable){
				return this->isNoErrorCopyable(id, sema_buffer) == this->isNoErrorMovable(id, sema_buffer);
			}else{
				return true;
			}

		}else{
			return is_movable;
		}
	}


	auto TypeManager::isForwardable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		const bool is_copyable = this->isCopyable(id);
		const bool is_movable = this->isMovable(id);

		if(is_copyable){
			if(is_movable){
				return this->isNoErrorCopyable(id, sema_buffer) == this->isNoErrorMovable(id, sema_buffer);
			}else{
				return true;
			}

		}else{
			return is_movable;
		}
	}


	auto TypeManager::isTriviallyForwardable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		const bool is_copyable = this->isCopyable(id);
		const bool is_movable = this->isMovable(id);

		if(is_copyable){
			if(is_movable){
				if(this->isNoErrorCopyable(id, sema_buffer) != this->isNoErrorMovable(id, sema_buffer)){ return false; }
				return this->isTriviallyCopyable(id) && this->isTriviallyMovable(id);
			}else{
				return this->isTriviallyCopyable(id);
			}

		}else{
			if(is_movable){
				return this->isTriviallyMovable(id);
				
			}else{
				return false;
			}
		}
	}
	auto TypeManager::isTriviallyForwardable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		const bool is_copyable = this->isCopyable(id);
		const bool is_movable = this->isMovable(id);

		if(is_copyable){
			if(is_movable){
				if(this->isNoErrorCopyable(id, sema_buffer) != this->isNoErrorMovable(id, sema_buffer)){ return false; }
				return this->isTriviallyCopyable(id) && this->isTriviallyMovable(id);
			}else{
				return this->isTriviallyCopyable(id);
			}

		}else{
			if(is_movable){
				return this->isTriviallyMovable(id);
				
			}else{
				return false;
			}
		}
	}


	auto TypeManager::isComptimeForwardable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		const bool is_copyable = this->isCopyable(id);
		const bool is_movable = this->isMovable(id);

		if(is_copyable){
			if(is_movable){
				if(this->isNoErrorCopyable(id, sema_buffer) != this->isNoErrorMovable(id, sema_buffer)){ return false; }
				return this->isComptimeCopyable(id, sema_buffer) && this->isComptimeMovable(id, sema_buffer);
			}else{
				return this->isComptimeCopyable(id, sema_buffer);
			}

		}else{
			if(is_movable){
				return this->isComptimeMovable(id, sema_buffer);
				
			}else{
				return false;
			}
		}
	}
	auto TypeManager::isComptimeForwardable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		const bool is_copyable = this->isCopyable(id);
		const bool is_movable = this->isMovable(id);

		if(is_copyable){
			if(is_movable){
				if(this->isNoErrorCopyable(id, sema_buffer) != this->isNoErrorMovable(id, sema_buffer)){ return false; }
				return this->isComptimeCopyable(id, sema_buffer) && this->isComptimeMovable(id, sema_buffer);
			}else{
				return this->isComptimeCopyable(id, sema_buffer);
			}

		}else{
			if(is_movable){
				return this->isComptimeMovable(id, sema_buffer);
				
			}else{
				return false;
			}
		}
	}


	auto TypeManager::isRuntimeForwardable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		const bool is_copyable = this->isCopyable(id);
		const bool is_movable = this->isMovable(id);

		if(is_copyable){
			if(is_movable){
				if(this->isNoErrorCopyable(id, sema_buffer) != this->isNoErrorMovable(id, sema_buffer)){ return false; }
				return this->isRuntimeCopyable(id, sema_buffer) && this->isRuntimeMovable(id, sema_buffer);
			}else{
				return this->isRuntimeCopyable(id, sema_buffer);
			}

		}else{
			if(is_movable){
				return this->isRuntimeMovable(id, sema_buffer);
				
			}else{
				return false;
			}
		}
	}
	auto TypeManager::isRuntimeForwardable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		const bool is_copyable = this->isCopyable(id);
		const bool is_movable = this->isMovable(id);

		if(is_copyable){
			if(is_movable){
				if(this->isNoErrorCopyable(id, sema_buffer) != this->isNoErrorMovable(id, sema_buffer)){ return false; }
				return this->isRuntimeCopyable(id, sema_buffer) && this->isRuntimeMovable(id, sema_buffer);
			}else{
				return this->isRuntimeCopyable(id, sema_buffer);
			}

		}else{
			if(is_movable){
				return this->isRuntimeMovable(id, sema_buffer);
				
			}else{
				return false;
			}
		}
	}


	auto TypeManager::isNoErrorForwardable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		const bool is_copyable = this->isCopyable(id);
		const bool is_movable = this->isMovable(id);

		if(is_copyable){
			if(is_movable){
				return this->isNoErrorCopyable(id, sema_buffer) && this->isNoErrorMovable(id, sema_buffer);
			}else{
				return this->isNoErrorCopyable(id, sema_buffer);
			}

		}else{
			if(is_movable){
				return this->isNoErrorMovable(id, sema_buffer);
				
			}else{
				return false;
			}
		}
	}
	auto TypeManager::isNoErrorForwardable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		const bool is_copyable = this->isCopyable(id);
		const bool is_movable = this->isMovable(id);

		if(is_copyable){
			if(is_movable){
				return this->isNoErrorCopyable(id, sema_buffer) && this->isNoErrorMovable(id, sema_buffer);
			}else{
				return this->isNoErrorCopyable(id, sema_buffer);
			}

		}else{
			if(is_movable){
				return this->isNoErrorMovable(id, sema_buffer);
				
			}else{
				return false;
			}
		}
	}


	auto TypeManager::isSafeForwardable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		const bool is_copyable = this->isCopyable(id);
		const bool is_movable = this->isMovable(id);

		if(is_copyable){
			if(is_movable){
				if(this->isNoErrorCopyable(id, sema_buffer) != this->isNoErrorMovable(id, sema_buffer)){ return false; }
				return this->isSafeCopyable(id, sema_buffer) && this->isSafeMovable(id, sema_buffer);
			}else{
				return this->isSafeCopyable(id, sema_buffer);
			}

		}else{
			if(is_movable){
				return this->isSafeMovable(id, sema_buffer);
				
			}else{
				return false;
			}
		}
	}
	auto TypeManager::isSafeForwardable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		const bool is_copyable = this->isCopyable(id);
		const bool is_movable = this->isMovable(id);

		if(is_copyable){
			if(is_movable){
				if(this->isNoErrorCopyable(id, sema_buffer) != this->isNoErrorMovable(id, sema_buffer)){ return false; }
				return this->isSafeCopyable(id, sema_buffer) && this->isSafeMovable(id, sema_buffer);
			}else{
				return this->isSafeCopyable(id, sema_buffer);
			}

		}else{
			if(is_movable){
				return this->isSafeMovable(id, sema_buffer);
				
			}else{
				return false;
			}
		}
	}




	///////////////////////////////////
	// comparable

	auto TypeManager::isComparable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COMPARE, SpecialMemberProp::AT_ALL>(id, &sema_buffer);
	}
	auto TypeManager::isComparable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COMPARE, SpecialMemberProp::AT_ALL>(id, &sema_buffer);
	}


	auto TypeManager::isTriviallyComparable(TypeInfo::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::COMPARE, SpecialMemberProp::TRIVIAL>(id, nullptr);
	}
	auto TypeManager::isTriviallyComparable(BaseType::ID id) const -> bool {
		return this->special_member_prop_check<SpecialMember::COMPARE, SpecialMemberProp::TRIVIAL>(id, nullptr);
	}


	auto TypeManager::isComptimeComparable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COMPARE, SpecialMemberProp::COMPTIME>(id, &sema_buffer);
	}
	auto TypeManager::isComptimeComparable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COMPARE, SpecialMemberProp::COMPTIME>(id, &sema_buffer);
	}


	auto TypeManager::isRuntimeComparable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COMPARE, SpecialMemberProp::RUNTIME>(id, &sema_buffer);
	}
	auto TypeManager::isRuntimeComparable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COMPARE, SpecialMemberProp::RUNTIME>(id, &sema_buffer);
	}


	auto TypeManager::isNoErrorComparable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COMPARE, SpecialMemberProp::NO_ERROR>(id, &sema_buffer);
	}
	auto TypeManager::isNoErrorComparable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COMPARE, SpecialMemberProp::NO_ERROR>(id, &sema_buffer);
	}


	auto TypeManager::isSafeComparable(TypeInfo::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COMPARE, SpecialMemberProp::SAFE>(id, &sema_buffer);
	}
	auto TypeManager::isSafeComparable(BaseType::ID id, const sema::SemaBuffer& sema_buffer) const -> bool {
		return this->special_member_prop_check<SpecialMember::COMPARE, SpecialMemberProp::SAFE>(id, &sema_buffer);
	}




	///////////////////////////////////
	// isPrimitive

	auto TypeManager::isPrimitive(TypeInfo::VoidableID id) const -> bool {
		if(id.isVoid()){ return false; }
		return this->isPrimitive(id.asTypeID());
	}

	auto TypeManager::isPrimitive(TypeInfo::ID id) const -> bool {
		const TypeInfo& type_info = this->getTypeInfo(id);
		if(type_info.qualifiers().empty()){ return this->isPrimitive(type_info.baseTypeID()); }
		return false;
	}

	auto TypeManager::isPrimitive(BaseType::ID id) const -> bool {
		return id.kind() == BaseType::Kind::PRIMITIVE;
	}


	///////////////////////////////////
	// isIntegral

	auto TypeManager::isIntegral(TypeInfo::VoidableID id) const -> bool {
		if(id.isVoid()){ return false; }
		return this->isIntegral(id.asTypeID());
	}

	auto TypeManager::isIntegral(TypeInfo::ID id) const -> bool {
		const TypeInfo& type_info = this->getTypeInfo(id);

		if(type_info.qualifiers().empty()){ return this->isIntegral(type_info.baseTypeID()); }

		return false;
	}


	auto TypeManager::isIntegral(BaseType::ID id) const -> bool {
		if(id.kind() != BaseType::Kind::PRIMITIVE){ return false; }

		const BaseType::Primitive& primitive = this->getPrimitive(id.primitiveID());

		switch(primitive.kind()){
			case Token::Kind::TYPE_INT:           return true;
			case Token::Kind::TYPE_ISIZE:         return true;
			case Token::Kind::TYPE_I_N:           return true;
			case Token::Kind::TYPE_UINT:          return true;
			case Token::Kind::TYPE_USIZE:         return true;
			case Token::Kind::TYPE_UI_N:          return true;
			case Token::Kind::TYPE_F16:           return false;
			case Token::Kind::TYPE_F32:           return false;
			case Token::Kind::TYPE_F64:           return false;
			case Token::Kind::TYPE_F80:           return false;
			case Token::Kind::TYPE_F128:          return false;
			case Token::Kind::TYPE_BYTE:          return true;
			case Token::Kind::TYPE_BOOL:          return false;
			case Token::Kind::TYPE_BOOL32:        return false;
			case Token::Kind::TYPE_CHAR:          return false;
			case Token::Kind::TYPE_RAWPTR:        return false;
			case Token::Kind::TYPE_TYPEID:        return false;
			case Token::Kind::TYPE_C_WCHAR:       return false;
			case Token::Kind::TYPE_C_SHORT:       return true;
			case Token::Kind::TYPE_C_USHORT:      return true;
			case Token::Kind::TYPE_C_INT:         return true;
			case Token::Kind::TYPE_C_UINT:        return true;
			case Token::Kind::TYPE_C_LONG:        return true;
			case Token::Kind::TYPE_C_ULONG:       return true;
			case Token::Kind::TYPE_C_LONG_LONG:   return true;
			case Token::Kind::TYPE_C_ULONG_LONG:  return true;
			case Token::Kind::TYPE_C_LONG_DOUBLE: return false;
			default: evo::debugFatalBreak("Not a type");
		}
	}


	///////////////////////////////////
	// isUnsignedIntegral

	auto TypeManager::isUnsignedIntegral(TypeInfo::VoidableID id) const -> bool {
		if(id.isVoid()){ return false; }
		return this->isUnsignedIntegral(id.asTypeID());
	}

	auto TypeManager::isUnsignedIntegral(TypeInfo::ID id) const -> bool {
		const TypeInfo& type_info = this->getTypeInfo(id);

		if(type_info.qualifiers().empty()){ return this->isUnsignedIntegral(type_info.baseTypeID()); }

		return false;
	}


	auto TypeManager::isUnsignedIntegral(BaseType::ID id) const -> bool {
		if(id.kind() != BaseType::Kind::PRIMITIVE){ return false; }

		const BaseType::Primitive& primitive = this->getPrimitive(id.primitiveID());

		switch(primitive.kind()){
			case Token::Kind::TYPE_INT:           return false;
			case Token::Kind::TYPE_ISIZE:         return false;
			case Token::Kind::TYPE_I_N:           return false;
			case Token::Kind::TYPE_UINT:          return true;
			case Token::Kind::TYPE_USIZE:         return true;
			case Token::Kind::TYPE_UI_N:          return true;
			case Token::Kind::TYPE_F16:           return false;
			case Token::Kind::TYPE_F32:           return false;
			case Token::Kind::TYPE_F64:           return false;
			case Token::Kind::TYPE_F80:           return false;
			case Token::Kind::TYPE_F128:          return false;
			case Token::Kind::TYPE_BYTE:          return true;
			case Token::Kind::TYPE_BOOL:          return false;
			case Token::Kind::TYPE_BOOL32:        return false;
			case Token::Kind::TYPE_CHAR:          return false;
			case Token::Kind::TYPE_RAWPTR:        return false;
			case Token::Kind::TYPE_TYPEID:        return false;
			case Token::Kind::TYPE_C_WCHAR:       return false;
			case Token::Kind::TYPE_C_SHORT:       return false;
			case Token::Kind::TYPE_C_USHORT:      return true;
			case Token::Kind::TYPE_C_INT:         return false;
			case Token::Kind::TYPE_C_UINT:        return true;
			case Token::Kind::TYPE_C_LONG:        return false;
			case Token::Kind::TYPE_C_ULONG:       return true;
			case Token::Kind::TYPE_C_LONG_LONG:   return false;
			case Token::Kind::TYPE_C_ULONG_LONG:  return true;
			case Token::Kind::TYPE_C_LONG_DOUBLE: return false;
			default: evo::debugFatalBreak("Not a type");
		}
	}


	///////////////////////////////////
	// isSignedIntegral

	auto TypeManager::isSignedIntegral(TypeInfo::VoidableID id) const -> bool {
		if(id.isVoid()){ return false; }
		return this->isSignedIntegral(id.asTypeID());
	}

	auto TypeManager::isSignedIntegral(TypeInfo::ID id) const -> bool {
		const TypeInfo& type_info = this->getTypeInfo(id);

		if(type_info.qualifiers().empty()){ return this->isSignedIntegral(type_info.baseTypeID()); }

		return false;
	}


	auto TypeManager::isSignedIntegral(BaseType::ID id) const -> bool {
		if(id.kind() != BaseType::Kind::PRIMITIVE){ return false; }

		const BaseType::Primitive& primitive = this->getPrimitive(id.primitiveID());

		switch(primitive.kind()){
			case Token::Kind::TYPE_INT:           return true;
			case Token::Kind::TYPE_ISIZE:         return true;
			case Token::Kind::TYPE_I_N:           return true;
			case Token::Kind::TYPE_UINT:          return false;
			case Token::Kind::TYPE_USIZE:         return false;
			case Token::Kind::TYPE_UI_N:          return false;
			case Token::Kind::TYPE_F16:           return false;
			case Token::Kind::TYPE_F32:           return false;
			case Token::Kind::TYPE_F64:           return false;
			case Token::Kind::TYPE_F80:           return false;
			case Token::Kind::TYPE_F128:          return false;
			case Token::Kind::TYPE_BYTE:          return false;
			case Token::Kind::TYPE_BOOL:          return false;
			case Token::Kind::TYPE_BOOL32:        return false;
			case Token::Kind::TYPE_CHAR:          return false;
			case Token::Kind::TYPE_RAWPTR:        return false;
			case Token::Kind::TYPE_TYPEID:        return false;
			case Token::Kind::TYPE_C_WCHAR:       return false;
			case Token::Kind::TYPE_C_SHORT:       return true;
			case Token::Kind::TYPE_C_USHORT:      return false;
			case Token::Kind::TYPE_C_INT:         return true;
			case Token::Kind::TYPE_C_UINT:        return false;
			case Token::Kind::TYPE_C_LONG:        return true;
			case Token::Kind::TYPE_C_ULONG:       return false;
			case Token::Kind::TYPE_C_LONG_LONG:   return true;
			case Token::Kind::TYPE_C_ULONG_LONG:  return false;
			case Token::Kind::TYPE_C_LONG_DOUBLE: return false;
			default: evo::debugFatalBreak("Not a type");
		}
	}


	///////////////////////////////////
	// isFloatingPoint

	auto TypeManager::isFloatingPoint(TypeInfo::VoidableID id) const -> bool {
		if(id.isVoid()){ return false; }
		return this->isFloatingPoint(id.asTypeID());
	}


	auto TypeManager::isFloatingPoint(TypeInfo::ID id) const -> bool {
		const TypeInfo& type_info = this->getTypeInfo(id);

		if(type_info.qualifiers().empty()){ return this->isFloatingPoint(type_info.baseTypeID()); }

		return false;
	}


	auto TypeManager::isFloatingPoint(BaseType::ID id) const -> bool {
		if(id.kind() != BaseType::Kind::PRIMITIVE){ return false; }

		const BaseType::Primitive& primitive = this->getPrimitive(id.primitiveID());
		switch(primitive.kind()){
			case Token::Kind::TYPE_INT:           return false;
			case Token::Kind::TYPE_ISIZE:         return false;
			case Token::Kind::TYPE_I_N:           return false;
			case Token::Kind::TYPE_UINT:          return false;
			case Token::Kind::TYPE_USIZE:         return false;
			case Token::Kind::TYPE_UI_N:          return false;
			case Token::Kind::TYPE_F16:           return true;
			case Token::Kind::TYPE_F32:           return true;
			case Token::Kind::TYPE_F64:           return true;
			case Token::Kind::TYPE_F80:           return true;
			case Token::Kind::TYPE_F128:          return true;
			case Token::Kind::TYPE_BYTE:          return false;
			case Token::Kind::TYPE_BOOL:          return false;
			case Token::Kind::TYPE_BOOL32:        return false;
			case Token::Kind::TYPE_CHAR:          return false;
			case Token::Kind::TYPE_RAWPTR:        return false;
			case Token::Kind::TYPE_TYPEID:        return false;
			case Token::Kind::TYPE_C_WCHAR:       return false;
			case Token::Kind::TYPE_C_SHORT:       return false;
			case Token::Kind::TYPE_C_USHORT:      return false;
			case Token::Kind::TYPE_C_INT:         return false;
			case Token::Kind::TYPE_C_UINT:        return false;
			case Token::Kind::TYPE_C_LONG:        return false;
			case Token::Kind::TYPE_C_ULONG:       return false;
			case Token::Kind::TYPE_C_LONG_LONG:   return false;
			case Token::Kind::TYPE_C_ULONG_LONG:  return false;
			case Token::Kind::TYPE_C_LONG_DOUBLE: return true;
			default: evo::debugFatalBreak("Not a type");
		}
	}



	///////////////////////////////////
	// isPointer


	auto TypeManager::isPointer(TypeInfo::VoidableID id) const -> bool {
		if(id.isVoid()){ return false; }
		return this->isPointer(id.asTypeID());
	}


	auto TypeManager::isPointer(TypeInfo::ID id) const -> bool {
		const TypeInfo& type_info = this->getTypeInfo(id);

		if(type_info.qualifiers().empty()){
			return this->isPointer(type_info.baseTypeID());
		}else{
			return type_info.isPointer();
		}
	}


	auto TypeManager::isPointer(BaseType::ID id) const -> bool {
		if(id.kind() != BaseType::Kind::PRIMITIVE){ return false; }
		return this->getPrimitive(id.primitiveID()).kind() == Token::Kind::TYPE_RAWPTR;
	}

	


	///////////////////////////////////
	// getUnderlyingType

	auto TypeManager::getUnderlyingType(TypeInfo::ID id) -> TypeInfo::ID {
		const TypeInfo& type_info = this->getTypeInfo(id);

		if(type_info.qualifiers().empty()){ return this->getUnderlyingType(type_info.baseTypeID()); }
		
		if(type_info.qualifiers().back().isPtr){
			return TypeManager::getTypeRawPtr();
		}else{
			return id;
		}
	}

	// TODO(PERF): optimize this function
	auto TypeManager::getUnderlyingType(BaseType::ID id) -> TypeInfo::ID {
		switch(id.kind()){
			case BaseType::Kind::DUMMY:             evo::debugFatalBreak("Dummy type should not be used");
			case BaseType::Kind::PRIMITIVE:         break;
			case BaseType::Kind::FUNCTION:          return this->getOrCreateTypeInfo(TypeInfo(id));
			case BaseType::Kind::ARRAY:             return this->getOrCreateTypeInfo(TypeInfo(id));
			case BaseType::Kind::ARRAY_DEDUCER:     evo::debugFatalBreak("Cannot get underlying type of this kind");
			case BaseType::Kind::ARRAY_REF:         return this->getOrCreateTypeInfo(TypeInfo(id));
			case BaseType::Kind::ARRAY_REF_DEDUCER: evo::debugFatalBreak("Cannot get underlying type of this kind");
			case BaseType::Kind::ALIAS: {
				const BaseType::Alias& alias = this->getAlias(id.aliasID());
				return this->getUnderlyingType(alias.aliasedType);
			} break;
			case BaseType::Kind::DISTINCT_ALIAS: {
				const BaseType::DistinctAlias& distinct_alias_info = this->getDistinctAlias(id.distinctAliasID());
				return this->getUnderlyingType(distinct_alias_info.underlyingType);
			} break;
			case BaseType::Kind::ALIAS_TEMPLATE:  evo::debugFatalBreak("Cannot get underlying type of this kind");
			case BaseType::Kind::ALIAS_TEMPLATE_DEDUCER: 
				evo::debugFatalBreak("Cannot get underlying type of this kind");
			case BaseType::Kind::STRUCT:          return this->getOrCreateTypeInfo(TypeInfo(id));
			case BaseType::Kind::STRUCT_TEMPLATE: evo::debugFatalBreak("Cannot get underlying type of this kind");
			case BaseType::Kind::STRUCT_TEMPLATE_DEDUCER:
				evo::debugFatalBreak("Cannot get underlying type of this kind");
			case BaseType::Kind::UNION:           return this->getOrCreateTypeInfo(TypeInfo(id));
			case BaseType::Kind::ENUM: {
				const BaseType::Enum& enum_type = this->getEnum(id.enumID());
				return this->getUnderlyingType(BaseType::ID(enum_type.underlyingTypeID));
			} break;
			case BaseType::Kind::TYPE_DEDUCER:       evo::debugFatalBreak("Cannot get underlying type of this kind");
			case BaseType::Kind::INTERFACE:          evo::debugFatalBreak("Cannot get underlying type of this kind");
			case BaseType::Kind::POLY_INTERFACE_REF: return this->getOrCreateTypeInfo(TypeInfo(id));
			case BaseType::Kind::INTERFACE_MAP: {
				const BaseType::InterfaceMap& interface_map_info = this->getInterfaceMap(id.interfaceMapID());
				return this->getUnderlyingType(interface_map_info.underlyingTypeID);
			} break;
			case BaseType::Kind::INTERFACE_PTR_MAP: {
				const BaseType::InterfacePtrMap& interface_map_info = this->getInterfacePtrMap(id.interfacePtrMapID());

				if(interface_map_info.isPolymorphic){
					return this->getOrCreateTypeInfo(TypeInfo(id));
				}else{
					return TypeManager::getTypeRawPtr();
				}
			} break;
		}

		const BaseType::Primitive& primitive = this->getPrimitive(id.primitiveID());
		switch(primitive.kind()){
			case Token::Kind::TYPE_INT: {
				return this->getOrCreateTypeInfo(
					TypeInfo(
						this->getOrCreatePrimitiveBaseType(
							Token::Kind::TYPE_I_N, uint32_t(this->numBytesOfGeneralRegister()) * 8
						)
					)
				);
			} break;

			case Token::Kind::TYPE_ISIZE: {
				return this->getOrCreateTypeInfo(
					TypeInfo(this->getOrCreatePrimitiveBaseType(
						Token::Kind::TYPE_I_N, uint32_t(this->numBytesOfPtr()) * 8
					))
				);
			} break;

			case Token::Kind::TYPE_I_N: {
				return this->getOrCreateTypeInfo(TypeInfo(id));
			} break;

			case Token::Kind::TYPE_UINT: {
				return this->getOrCreateTypeInfo(
					TypeInfo(
						this->getOrCreatePrimitiveBaseType(
							Token::Kind::TYPE_UI_N, uint32_t(this->numBytesOfGeneralRegister()) * 8
						)
					)
				);
			} break;

			case Token::Kind::TYPE_USIZE: {
				return this->getOrCreateTypeInfo(
					TypeInfo(
						this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, uint32_t(this->numBytesOfPtr()) * 8)
					)
				);
			} break;

			case Token::Kind::TYPE_UI_N: {
				return this->getOrCreateTypeInfo(TypeInfo(id));
			} break;

			case Token::Kind::TYPE_F16: {
				return TypeManager::getTypeF16();
			} break;

			case Token::Kind::TYPE_F32: {
				return TypeManager::getTypeF32();
			} break;

			case Token::Kind::TYPE_F64: {
				return TypeManager::getTypeF64();
			} break;

			case Token::Kind::TYPE_F80: {
				return TypeManager::getTypeF80();
			} break;

			case Token::Kind::TYPE_F128: {
				return TypeManager::getTypeF128();
			} break;

			case Token::Kind::TYPE_BYTE: {
				return this->getOrCreateTypeInfo(
					TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 8))
				);
			} break;

			case Token::Kind::TYPE_BOOL: {
				return TypeManager::getTypeBool();
			} break;

			case Token::Kind::TYPE_BOOL32: {
				return TypeManager::getTypeBool32();
			} break;

			case Token::Kind::TYPE_CHAR: {
				return this->getOrCreateTypeInfo(
					TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_I_N, 8))
				);
			} break;

			case Token::Kind::TYPE_RAWPTR: {
				return TypeManager::getTypeRawPtr();
			} break;

			case Token::Kind::TYPE_TYPEID: {
				return this->getOrCreateTypeInfo(
					TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32))
				);
			} break;

			case Token::Kind::TYPE_C_WCHAR: {
				if(this->getTarget().platform == core::Target::Platform::WINDOWS){
					return this->getOrCreateTypeInfo(
						TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_I_N, 16))
					);
				}else{
					return this->getOrCreateTypeInfo(
						TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_I_N, 32))
					);
				}
			} break;

			case Token::Kind::TYPE_C_SHORT: {
				return this->getOrCreateTypeInfo(
					TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_I_N, 16))
				);
			} break;

			case Token::Kind::TYPE_C_INT: {
				return this->getOrCreateTypeInfo(
					TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_I_N, 32))
				);
			} break;

			case Token::Kind::TYPE_C_LONG: {
				const uint32_t size = this->getTarget().platform == core::Target::Platform::LINUX ? 64 : 32;
				return this->getOrCreateTypeInfo(
					TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_I_N, size))
				);
			} break;

			case Token::Kind::TYPE_C_LONG_LONG: {
				return this->getOrCreateTypeInfo(
					TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_I_N, 64))
				);
			} break;

			case Token::Kind::TYPE_C_USHORT: {
				return this->getOrCreateTypeInfo(
					TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 16))
				);
			} break;

			case Token::Kind::TYPE_C_UINT: {
				return this->getOrCreateTypeInfo(
					TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32))
				);
			} break;

			case Token::Kind::TYPE_C_ULONG: {
				const uint32_t size = this->getTarget().platform == core::Target::Platform::LINUX ? 64 : 32;
				return this->getOrCreateTypeInfo(
					TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, size))
				);
			} break;

			case Token::Kind::TYPE_C_ULONG_LONG: {
				return this->getOrCreateTypeInfo(
					TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 64))
				);
			} break;

			case Token::Kind::TYPE_C_LONG_DOUBLE: {
				if(this->getTarget().platform == core::Target::Platform::WINDOWS){
					return this->getOrCreateTypeInfo(
						TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_F64))
					);
				}else{
					return this->getOrCreateTypeInfo(
						TypeInfo(this->getOrCreatePrimitiveBaseType(Token::Kind::TYPE_F128))
					);
				}
			} break;

			default: evo::debugFatalBreak("Not a type");
		}
	}



	///////////////////////////////////
	// min / max

	static auto calc_min_signed(size_t width) -> core::GenericInt {
		return core::GenericInt(unsigned(width), 1, false).ushl(core::GenericInt::create(unsigned(width) - 1)).result;
	}

	static auto calc_max_signed(size_t width) -> core::GenericInt {
		return calc_min_signed(unsigned(width)).usub(core::GenericInt(unsigned(width), 1)).result;
	}

	static auto calc_max_unsigned(size_t width) -> core::GenericInt {
		return core::GenericInt(unsigned(width), 0, false).usub(core::GenericInt(unsigned(width), 1, false)).result;
	}

	static auto float_data_from_exponent(unsigned width, int exponent, unsigned precision) -> core::GenericInt {
		return core::GenericInt(width, unsigned(exponent), false).ushl(core::GenericInt(width, precision)).result;
	}

	static auto calc_float_max(unsigned width, int exponent, unsigned precision) -> core::GenericInt {
		return float_data_from_exponent(width, exponent, precision).bitwiseOr(
			core::GenericInt(width, 1)
				.ushl(core::GenericInt(width, precision - 1)).result
				.usub(core::GenericInt(width, 1)).result
		);
	}



	auto TypeManager::getMin(TypeInfo::ID id) const -> core::GenericValue {
		const TypeInfo& type_info = this->getTypeInfo(id);
		evo::debugAssert(type_info.qualifiers().empty(), "Can only get min of primitive");

		return this->getMin(type_info.baseTypeID());
	}

	auto TypeManager::getMin(BaseType::ID id) const -> core::GenericValue {
		const BaseType::Primitive& primitive = this->getPrimitive(id.primitiveID());
		switch(primitive.kind()){
			case Token::Kind::TYPE_INT: return core::GenericValue(calc_min_signed(this->numBytesOfGeneralRegister()*8));
			case Token::Kind::TYPE_ISIZE: return core::GenericValue(calc_min_signed(this->numBytesOfPtr() * 8));
			case Token::Kind::TYPE_I_N:   return core::GenericValue(calc_min_signed(primitive.bitWidth()));

			case Token::Kind::TYPE_UINT:
				return core::GenericValue(core::GenericInt(unsigned(this->numBytesOfGeneralRegister() * 8), 0));

			case Token::Kind::TYPE_USIZE: 
				return core::GenericValue(core::GenericInt(unsigned(this->numBytesOfPtr() * 8), 0));

			case Token::Kind::TYPE_UI_N:  return core::GenericValue(core::GenericInt(primitive.bitWidth(), 0));

			case Token::Kind::TYPE_F16:
				return core::GenericValue(core::GenericFloat::createF16(float_data_from_exponent(16, 15, 11)).neg());

			case Token::Kind::TYPE_F32:
				return core::GenericValue(core::GenericFloat::createF32(float_data_from_exponent(32, 127, 24)).neg());

			case Token::Kind::TYPE_F64:
				return core::GenericValue(core::GenericFloat::createF64(float_data_from_exponent(64, 1023, 53)).neg());

			case Token::Kind::TYPE_F80:
				return core::GenericValue(core::GenericFloat::createF80(float_data_from_exponent(80, 16383, 64)).neg());

			case Token::Kind::TYPE_F128:
				return core::GenericValue(
					core::GenericFloat::createF128(float_data_from_exponent(128, 16383, 113)).neg()
				);


			case Token::Kind::TYPE_BYTE:   return core::GenericValue(core::GenericInt(8, 0));
			case Token::Kind::TYPE_BOOL:   return core::GenericValue(false);
			case Token::Kind::TYPE_BOOL32: return core::GenericValue(false);
			case Token::Kind::TYPE_CHAR:   return core::GenericValue(calc_min_signed(8));

			case Token::Kind::TYPE_RAWPTR:
				return core::GenericValue(core::GenericInt(unsigned(this->numBytesOfPtr() * 8), 0));

			case Token::Kind::TYPE_TYPEID: return core::GenericValue(core::GenericInt(32, 0));

			case Token::Kind::TYPE_C_WCHAR:
				return core::GenericValue(
					core::GenericInt(this->getTarget().platform == core::Target::Platform::WINDOWS ? 16 : 32, 0)
				);

			case Token::Kind::TYPE_C_SHORT: return core::GenericValue(calc_min_signed(16));
			case Token::Kind::TYPE_C_INT:   return core::GenericValue(calc_min_signed(32));
				
			case Token::Kind::TYPE_C_LONG:
				return core::GenericValue(
					calc_min_signed(this->getTarget().platform == core::Target::Platform::LINUX ? 64 : 32)
				);

			case Token::Kind::TYPE_C_LONG_LONG: return core::GenericValue(calc_min_signed(32));
			case Token::Kind::TYPE_C_USHORT:   return core::GenericValue(core::GenericInt(16, 0));
			case Token::Kind::TYPE_C_UINT:     return core::GenericValue(core::GenericInt(32, 0));

			case Token::Kind::TYPE_C_ULONG:     
				return core::GenericValue(
					core::GenericInt(this->getTarget().platform == core::Target::Platform::LINUX ? 64 : 32, 0)
				);

			case Token::Kind::TYPE_C_ULONG_LONG: return core::GenericValue(core::GenericInt(64, 0));

			case Token::Kind::TYPE_C_LONG_DOUBLE: {
				if(this->getTarget().platform == core::Target::Platform::WINDOWS){
					return core::GenericValue(
						core::GenericFloat::createF64(float_data_from_exponent(64, 1023, 53)).neg()
					);
				}else{
					return core::GenericValue(
						core::GenericFloat::createF128(float_data_from_exponent(128, 16383, 113)).neg()
					);
				}
			} break;

			default: evo::debugFatalBreak("Not a type");
		}
	}



	auto TypeManager::getNormalizedMin(TypeInfo::ID id) const -> core::GenericValue {
		const TypeInfo& type_info = this->getTypeInfo(id);
		evo::debugAssert(type_info.qualifiers().empty(), "Can only get min of primitive");

		return this->getNormalizedMin(type_info.baseTypeID());
	}

	auto TypeManager::getNormalizedMin(BaseType::ID id) const -> core::GenericValue {
		const BaseType::Primitive& primitive = this->getPrimitive(id.primitiveID());
		switch(primitive.kind()){
			case Token::Kind::TYPE_INT: return core::GenericValue(calc_min_signed(this->numBytesOfGeneralRegister()*8));
			case Token::Kind::TYPE_ISIZE: return core::GenericValue(calc_min_signed(this->numBytesOfPtr() * 8));
			case Token::Kind::TYPE_I_N:   return core::GenericValue(calc_min_signed(primitive.bitWidth()));

			case Token::Kind::TYPE_UINT:
				return core::GenericValue(core::GenericInt(unsigned(this->numBytesOfGeneralRegister() * 8), 0));

			case Token::Kind::TYPE_USIZE:
				return core::GenericValue(core::GenericInt(unsigned(this->numBytesOfPtr() * 8), 0));
				
			case Token::Kind::TYPE_UI_N: return core::GenericValue(core::GenericInt(primitive.bitWidth(), 0));

			case Token::Kind::TYPE_F16:
				return core::GenericValue(core::GenericFloat::createF16(float_data_from_exponent(16, 1, 11)));

			case Token::Kind::TYPE_F32:
				return core::GenericValue(core::GenericFloat::createF32(float_data_from_exponent(32, 1, 24)));

			case Token::Kind::TYPE_F64:
				return core::GenericValue(core::GenericFloat::createF64(float_data_from_exponent(64, 1, 53)));

			case Token::Kind::TYPE_F80:
				return core::GenericValue(core::GenericFloat::createF80(float_data_from_exponent(80, 1, 64)));

			case Token::Kind::TYPE_F128:
				return core::GenericValue(core::GenericFloat::createF128(float_data_from_exponent(128, 1, 113)));


			case Token::Kind::TYPE_BYTE:   return core::GenericValue(core::GenericInt(8, 0));
			case Token::Kind::TYPE_BOOL:   return core::GenericValue(false);
			case Token::Kind::TYPE_BOOL32: return core::GenericValue(false);
			case Token::Kind::TYPE_CHAR:   return core::GenericValue(calc_min_signed(8));

			case Token::Kind::TYPE_RAWPTR:
				return core::GenericValue(core::GenericInt(unsigned(this->numBytesOfPtr() * 8), 0));

			case Token::Kind::TYPE_TYPEID: return core::GenericValue(core::GenericInt(32, 0));

			case Token::Kind::TYPE_C_WCHAR:
				return core::GenericValue(
					core::GenericInt(this->getTarget().platform == core::Target::Platform::WINDOWS ? 16 : 32, 0)
				);

			case Token::Kind::TYPE_C_SHORT: return core::GenericValue(calc_min_signed(16));
			case Token::Kind::TYPE_C_INT:   return core::GenericValue(calc_min_signed(32));
				
			case Token::Kind::TYPE_C_LONG:
				return core::GenericValue(
					calc_min_signed(this->getTarget().platform == core::Target::Platform::LINUX ? 64 : 32)
				);

			case Token::Kind::TYPE_C_LONG_LONG: return core::GenericValue(calc_min_signed(32));
			case Token::Kind::TYPE_C_USHORT:   return core::GenericValue(core::GenericInt(16, 0));
			case Token::Kind::TYPE_C_UINT:     return core::GenericValue(core::GenericInt(32, 0));

			case Token::Kind::TYPE_C_ULONG:     
				return core::GenericValue(
					core::GenericInt(this->getTarget().platform == core::Target::Platform::LINUX ? 64 : 32, 0)
				);

			case Token::Kind::TYPE_C_ULONG_LONG: return core::GenericValue(core::GenericInt(64, 0));

			case Token::Kind::TYPE_C_LONG_DOUBLE: {
				if(this->getTarget().platform == core::Target::Platform::WINDOWS){
					return core::GenericValue(core::GenericFloat::createF64(float_data_from_exponent(64, 1, 53)));
				}else{
					return core::GenericValue(core::GenericFloat::createF128(float_data_from_exponent(128, 1, 113)));
				}
			} break;

			default: evo::debugFatalBreak("Not a type");
		}
	}



	auto TypeManager::getMax(TypeInfo::ID id) const -> core::GenericValue {
		const TypeInfo& type_info = this->getTypeInfo(id);
		evo::debugAssert(type_info.qualifiers().empty(), "Can only get max of primitive");

		return this->getMax(type_info.baseTypeID());
	}

	auto TypeManager::getMax(BaseType::ID id) const -> core::GenericValue {
		const BaseType::Primitive& primitive = this->getPrimitive(id.primitiveID());
		switch(primitive.kind()){
			case Token::Kind::TYPE_INT: return core::GenericValue(calc_max_signed(this->numBytesOfGeneralRegister()*8));
			case Token::Kind::TYPE_ISIZE: return core::GenericValue(calc_max_signed(this->numBytesOfPtr() * 8));
			case Token::Kind::TYPE_I_N:   return core::GenericValue(calc_max_signed(primitive.bitWidth()));

			case Token::Kind::TYPE_UINT:
				return core::GenericValue(calc_max_unsigned(this->numBytesOfGeneralRegister() * 8));

			case Token::Kind::TYPE_USIZE: return core::GenericValue(calc_max_unsigned(this->numBytesOfPtr() * 8));
			case Token::Kind::TYPE_UI_N:  return core::GenericValue(calc_max_unsigned(primitive.bitWidth()));

			case Token::Kind::TYPE_F16:
				return core::GenericValue(core::GenericFloat::createF16(calc_float_max(16, 15, 11)));

			case Token::Kind::TYPE_F32:
				return core::GenericValue(core::GenericFloat::createF32(calc_float_max(32, 127, 24)));

			case Token::Kind::TYPE_F64:
				return core::GenericValue(core::GenericFloat::createF64(calc_float_max(64, 1023, 53)));

			case Token::Kind::TYPE_F80:
				// TODO(FUTURE): is this correct? 
				// 		Doing it the correct way seems to make `llvm::APFloat::toString` print "NaN"
				return core::GenericValue(core::GenericFloat::createF128(calc_float_max(128, 16383, 113)).asF80());
				// return core::GenericValue(core::GenericFloat::createF80(calc_float_max(80, 16383, 64)));

			case Token::Kind::TYPE_F128:
				return core::GenericValue(core::GenericFloat::createF128(calc_float_max(128, 16383, 113)));


			case Token::Kind::TYPE_BYTE:   return core::GenericValue(calc_max_unsigned(8));
			case Token::Kind::TYPE_BOOL:   return core::GenericValue(true);
			case Token::Kind::TYPE_BOOL32: return core::GenericValue(true);
			case Token::Kind::TYPE_CHAR:   return core::GenericValue(calc_max_signed(8));
			case Token::Kind::TYPE_RAWPTR: return core::GenericValue(calc_max_unsigned(this->numBytesOfPtr() * 8));
			case Token::Kind::TYPE_TYPEID: return core::GenericValue(calc_max_unsigned(32));

			case Token::Kind::TYPE_C_WCHAR:
				return core::GenericValue(
					calc_max_unsigned(this->getTarget().platform == core::Target::Platform::WINDOWS ? 16 : 32)
				);

			case Token::Kind::TYPE_C_SHORT: return core::GenericValue(calc_max_signed(16));
			case Token::Kind::TYPE_C_INT:   return core::GenericValue(calc_max_signed(32));

			case Token::Kind::TYPE_C_LONG:      
				return core::GenericValue(
					calc_max_signed(this->getTarget().platform == core::Target::Platform::LINUX ? 64 : 32)
				);

			case Token::Kind::TYPE_C_LONG_LONG:  return core::GenericValue(calc_max_signed(32));
			case Token::Kind::TYPE_C_USHORT:    return core::GenericValue(calc_max_unsigned(16));
			case Token::Kind::TYPE_C_UINT:      return core::GenericValue(calc_max_unsigned(32));

			case Token::Kind::TYPE_C_ULONG:
				return core::GenericValue(
					calc_max_unsigned(this->getTarget().platform == core::Target::Platform::LINUX ? 64 : 32)
				);
				
			case Token::Kind::TYPE_C_ULONG_LONG: return core::GenericValue(calc_max_unsigned(64));

			case Token::Kind::TYPE_C_LONG_DOUBLE: {
				if(this->getTarget().platform == core::Target::Platform::WINDOWS){
					return core::GenericValue(core::GenericFloat::createF64(float_data_from_exponent(64, 1023, 53)));
				}else{
					return core::GenericValue(
						core::GenericFloat::createF128(float_data_from_exponent(128, 16383, 113))
					);
				}
			} break;

			default: evo::debugFatalBreak("Not a type");
		}
	}




	template<bool DECAY_DISTINCT_ALIAS, bool DECAY_INTERFACE_MAP>
	auto TypeManager::decay_type_impl(TypeInfo::ID type_id) -> TypeInfo::ID {
		if(type_id.isTemplateDeclInstantiation()){ return type_id; }

		BaseType::ID base_type_id = BaseType::ID::dummy();
		auto qualifiers = evo::SmallVector<TypeInfo::Qualifier>();

		bool should_continue = true;
		while(should_continue){
			const TypeInfo& type_info = this->getTypeInfo(type_id);

			base_type_id = type_info.baseTypeID();

			for(const TypeInfo::Qualifier& qualifier : type_info.qualifiers() | std::views::reverse){
				qualifiers.insert(qualifiers.begin(), qualifier);
			}


			switch(base_type_id.kind()){
				case BaseType::Kind::ARRAY: {
					const BaseType::Array& array_type = this->getArray(type_info.baseTypeID().arrayID());

					base_type_id = this->getOrCreateArray(
						BaseType::Array(
							this->decay_type_impl<DECAY_DISTINCT_ALIAS, DECAY_INTERFACE_MAP>(
								array_type.elementTypeID
							),
							evo::copy(array_type.dimensions),
							evo::copy(array_type.terminator)
						)
					);

					should_continue = false;
				} break;

				case BaseType::Kind::ARRAY_REF: {
					const BaseType::ArrayRef& array_ref_type =
						this->getArrayRef(type_info.baseTypeID().arrayRefID());

					base_type_id = this->getOrCreateArrayRef(
						BaseType::ArrayRef(
							this->decay_type_impl<DECAY_DISTINCT_ALIAS, DECAY_INTERFACE_MAP>(
								array_ref_type.elementTypeID
							),
							evo::copy(array_ref_type.dimensions),
							evo::copy(array_ref_type.terminator),
							array_ref_type.isMut
						)
					);

					should_continue = false;
				} break;

				case BaseType::Kind::ALIAS: {
					const BaseType::Alias& alias = this->getAlias(type_info.baseTypeID().aliasID());
					type_id = alias.aliasedType;
				} break;

				case BaseType::Kind::DISTINCT_ALIAS: {
					if constexpr(DECAY_DISTINCT_ALIAS){
						const BaseType::DistinctAlias& distinct_alias = 
							this->getDistinctAlias(type_info.baseTypeID().distinctAliasID());

						type_id = distinct_alias.underlyingType;

					}else{
						should_continue = false;
					}
				} break;

				case BaseType::Kind::INTERFACE_MAP: {
					if constexpr(DECAY_INTERFACE_MAP){
						const BaseType::InterfaceMap& interface_map = 
							this->getInterfaceMap(type_info.baseTypeID().interfaceMapID());

						type_id = interface_map.underlyingTypeID;

					}else{
						should_continue = false;
					}
				} break;

				default: {
					should_continue = false;
				} break;
			}
		}

		return this->getOrCreateTypeInfo(TypeInfo(base_type_id, std::move(qualifiers)));
	}


	auto TypeManager::decay_type_false_false(TypeInfo::ID type_id) -> TypeInfo::ID {
		return this->decay_type_impl<false, false>(type_id);
	}

	auto TypeManager::decay_type_false_true(TypeInfo::ID type_id) -> TypeInfo::ID {
		return this->decay_type_impl<false, true>(type_id);
	}

	auto TypeManager::decay_type_true_false(TypeInfo::ID type_id) -> TypeInfo::ID {
		return this->decay_type_impl<true, false>(type_id);
	}

	auto TypeManager::decay_type_true_true(TypeInfo::ID type_id) -> TypeInfo::ID {
		return this->decay_type_impl<true, true>(type_id);
	}



}