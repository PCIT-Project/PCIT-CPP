////////////////////////////////////////////////////////////////////////////////////
//                                                                                //
// Part of PCIT-CPP, under the Apache License v2.0 with LLVM and PCIT exceptions. //
// You may not use this file except in compliance with the License.               //
// See `https://github.com/PCIT-Project/PCIT-CPP/blob/main/LICENSE`for info.      //
//                                                                                //
////////////////////////////////////////////////////////////////////////////////////


#pragma once

#include <stack>
#include <unordered_set>

#include <Evo.hpp>
#include <PCIT_core.hpp>
#include <PIR.hpp>

#include "../../include/sema/sema.hpp"
#include "../../include/TypeManager.hpp"



namespace pcit::panther{
	
	struct SemaToPIRDataVTableID{
		BaseType::Interface::ID interface_id;
		TypeInfo::ID impl_id;
		evo::SmallVector<BaseType::Interface::ID> parent_interface_ids{};

		[[nodiscard]] auto operator==(const SemaToPIRDataVTableID&) const -> bool = default;
	};

}



namespace std{


	template<>
	struct hash<pcit::panther::SemaToPIRDataVTableID>{
		auto operator()(const pcit::panther::SemaToPIRDataVTableID& key) const noexcept -> size_t {
			size_t hash = evo::hashCombine(
				std::hash<uint32_t>{}(key.interface_id.get()), std::hash<pcit::panther::TypeInfo::ID>{}(key.impl_id)
			);

			for(const pcit::panther::BaseType::Interface::ID parent_interface_id : key.parent_interface_ids){
				hash = evo::hashCombine(hash, std::hash<uint32_t>{}(parent_interface_id.get()));
			}

			return hash;
		};
	};

	
}



namespace pcit::panther{


	class SemaToPIRData{
		public:
			struct Config{
				bool includeDebugInfo;
				bool useReadableNames;
				bool checkedMath;
			};
			
			struct FuncInfo{
				evo::SmallVector<evo::Variant<std::monostate, pir::Function::ID, pir::ExternalFunction::ID>> pir_ids;
			};


			struct FuncTypeInfo{
				struct Param{
					std::optional<pir::Type> reference_type;
					std::optional<uint32_t> in_param_index;

					[[nodiscard]] auto is_copy() const -> bool { return this->reference_type.has_value() == false; }
				};

				struct ReturnParam{
					pir::Expr expr;
					pir::Type reference_type;
				};

				pir::Type return_type;
				bool isImplicitRVO;
				bool isNoReturn;
				evo::SmallVector<Param> params;
				evo::SmallVector<ReturnParam> return_params; // only used if they are out params
				std::optional<pir::Type> error_return_type;
				std::optional<pir::meta::Type> error_return_meta_type_reference;
			};

			struct UnionTypeInfo{
				struct FieldTypeInfo{
					std::optional<pir::Type> pir_type; // nullopt if `Void`
					size_t tag_member_index; // 0 if untagged

					[[nodiscard]] auto isVoid() const -> bool { return this->pir_type.has_value() == false; }
					[[nodiscard]] auto needsPadding() const -> bool { return this->tag_member_index == 2; }
				};

				evo::SmallVector<FieldTypeInfo> field_types{};
			};


			struct JITBuildFuncs{
				pir::ExternalFunction::ID create_panther_build = pir::ExternalFunction::ID::dummy();
			};

			struct ComptimeExecutionEngineFuncs{
				pir::ExternalFunction::ID print                = pir::ExternalFunction::ID::dummy();
				pir::ExternalFunction::ID println              = pir::ExternalFunction::ID::dummy();
				pir::ExternalFunction::ID get_integer_type_id  = pir::ExternalFunction::ID::dummy();
				pir::ExternalFunction::ID alloc                = pir::ExternalFunction::ID::dummy();
				pir::ExternalFunction::ID dealloc              = pir::ExternalFunction::ID::dummy();
				pir::ExternalFunction::ID make_comptime_buffer = pir::ExternalFunction::ID::dummy();
			};

			using VTableID = SemaToPIRDataVTableID;


			struct InterfaceInfo{
				std::optional<pir::Type> vtable_type;
				evo::SmallVector<std::optional<pir::Type>> error_return_types;
			};

			struct RuntimeInterfaceImplInfo{
				BaseType::Interface::ID interface_id;
				evo::SmallVector<BaseType::Interface::ID> parent_interface_ids;
				TypeInfo::ID type_id;
				evo::ArrayProxy<BaseType::Interface::Impl::MethodOrMember> funcs;
			};

			struct PIRType{
				pir::Type pir_type;
				std::optional<pir::meta::StructType::ID> meta_type_id;
			};

		public:
			SemaToPIRData(Config&& _config) : config(_config) {}
			~SemaToPIRData() = default;

			[[nodiscard]] auto getConfig() const -> const Config& { return this->config; }

			[[nodiscard]] auto getInterfacePtrType(pir::Module& module) -> const PIRType&;


			// only needed to add if polymorphic (has a vtable)
			auto addRuntimeInterfaceImpl(
				BaseType::Interface::ID interface_id,
				evo::SmallVector<BaseType::Interface::ID>&& parent_interface_ids,
				TypeInfo::ID type_id,
				evo::ArrayProxy<BaseType::Interface::Impl::MethodOrMember> funcs
			) -> void {
				const auto lock = std::scoped_lock(this->runtime_interface_impls_lock);
				this->runtime_interface_impls.emplace_back(
					interface_id, std::move(parent_interface_ids), type_id, funcs
				);
			}

			[[nodiscard]] auto getRuntimeInterfaceImpls() const 
			-> evo::IterRange<evo::StepVector<RuntimeInterfaceImplInfo>::const_iterator> {
				return evo::IterRange<evo::StepVector<RuntimeInterfaceImplInfo>::const_iterator>(
					this->runtime_interface_impls.begin(), this->runtime_interface_impls.end()
				);
			}



			[[nodiscard]] auto getArrayRefType(
				pir::Module& module,
				class Context& context,
				BaseType::ArrayRef::ID array_ref_id,
				const std::function<pir::meta::Type(TypeInfo::ID)>& get_data_ptr_meta_type
			) -> const PIRType&;
			[[nodiscard]] auto getArrayRefType(
				pir::Module& module,
				class Context& context,
				TypeInfo::ID array_ref_id, 
				const std::function<pir::meta::Type(TypeInfo::ID)>& get_data_ptr_meta_type
			) -> const PIRType&;


			[[nodiscard]] auto lookupGlobalVar(pir::GlobalVar::ID id) const -> std::optional<sema::GlobalVar::ID>;
			[[nodiscard]] auto lookupGlobalString(pir::GlobalVar::ID id) const -> std::optional<sema::StringValue::ID>;
			[[nodiscard]] auto lookupVTable(pir::GlobalVar::ID id) const -> std::optional<VTableID>;
			[[nodiscard]] auto lookupSingleMethodVTable(pir::Function::ID id) const -> std::optional<VTableID>;

			[[nodiscard]] auto lookupFuncPtr(pir::Function::ID id) const -> std::optional<sema::Func::ID> {
				const auto lock = std::scoped_lock(this->func_ptr_map_lock);
				const auto find = this->func_ptr_map.find(id);
				if(find != this->func_ptr_map.end()){ return find->second; }
				return std::nullopt;
			}


			[[nodiscard]] auto lookupFunction(sema::Func::ID func_id) -> pir::Function::ID {
				return this->get_func(func_id).pir_ids[0].as<pir::Function::ID>();
			}



			//////////////////
			// comptime execution engine

			[[nodiscard]] auto getComptimeExecutionEngineFuncs() -> ComptimeExecutionEngineFuncs& {
				return this->comptime_execution_engine_funcs;
			}

			auto addComptimeBuffer(sema::Expr expr, pir::GlobalVar::ID global_var_id) -> void {
				const auto lock = std::scoped_lock(this->comptime_buffers_lock);
				this->comptime_buffers.emplace(expr, global_var_id);
				this->reverse_comptime_buffers.emplace(global_var_id, expr);
			}

			[[nodiscard]] auto lookupComptimeBuffer(sema::Expr expr) -> std::optional<pir::GlobalVar::ID> {
				const auto lock = std::scoped_lock(this->comptime_buffers_lock);
				const auto find = this->comptime_buffers.find(expr);
				if(find != this->comptime_buffers.end()){ return find->second; }
				return std::nullopt;
			}

			[[nodiscard]] auto lookupComptimeBuffer(pir::GlobalVar::ID global_var_id) -> std::optional<sema::Expr> {
				const auto lock = std::scoped_lock(this->comptime_buffers_lock);
				const auto find = this->reverse_comptime_buffers.find(global_var_id);
				if(find != this->reverse_comptime_buffers.end()){ return find->second; }
				return std::nullopt;
			}


			//////////////////
			// JIT build funcs

			[[nodiscard]] auto getJITBuildFuncs() const -> const JITBuildFuncs& {
				return this->jit_build_funcs;
			}

			auto createJITBuildFuncDecls(pir::Module& module) -> void;




		private:
			auto create_global_var(sema::GlobalVar::ID global_var_id, pir::GlobalVar::ID pir_id) -> void {
				const auto lock = std::scoped_lock(this->global_vars_lock);
				const auto emplace_result = this->global_vars.emplace(global_var_id, pir_id);
				this->reverse_global_vars.emplace(pir_id, global_var_id);
				evo::debugAssert(emplace_result.second, "This global var id was already added to PIR lower");
			}

			[[nodiscard]] auto get_global_var(sema::GlobalVar::ID global_var_id) -> pir::GlobalVar::ID {
				const auto lock = std::scoped_lock(this->global_vars_lock);
				evo::debugAssert(this->global_vars.contains(global_var_id), "Doesn't have this global var");
				return this->global_vars.at(global_var_id);
			}



			auto create_global_string(sema::StringValue::ID global_string_id, pir::GlobalVar::ID pir_id) -> void {
				const auto lock = std::scoped_lock(this->global_strings_lock);
				this->global_strings.emplace(global_string_id, pir_id);
				this->reverse_global_strings.emplace(pir_id, global_string_id);
			}

			[[nodiscard]] auto get_global_string(sema::StringValue::ID string_value_id) -> pir::GlobalVar::ID {
				const auto lock = std::scoped_lock(this->global_vars_lock);
				evo::debugAssert(this->global_strings.contains(string_value_id), "Doesn't have this global string");
				return this->global_strings.at(string_value_id);
			}



			auto create_func(sema::Func::ID func_id, auto&&... func_info_args) -> void {
				this->func_infos.get(func_id).emplaceValue(std::forward<decltype(func_info_args)>(func_info_args)...);
			}

			[[nodiscard]] auto get_func(sema::Func::ID func_id) -> FuncInfo& {
				return this->func_infos.get(func_id).getValue();
			}



			// returns true if added
			auto add_extern_func_if_needed(const std::string& func_name) -> bool {
				const auto lock = std::scoped_lock(this->extern_funcs_lock);
				const auto emplace_result = this->extern_funcs.emplace(func_name);
				return emplace_result.second;
			}
			auto add_extern_func_if_needed(std::string&& func_name) -> bool {
				const auto lock = std::scoped_lock(this->extern_funcs_lock);
				const auto emplace_result = this->extern_funcs.emplace(std::move(func_name));
				return emplace_result.second;
			}


			auto add_func_ptr(pir::Function::ID pir_id, sema::Func::ID func_id) -> void {
				const auto lock = std::scoped_lock(this->func_ptr_map_lock);
				this->func_ptr_map.emplace(pir_id, func_id);
			}


			auto create_vtable(VTableID&& vtable_id, pir::GlobalVar::ID pir_id) -> void {
				const auto lock = std::scoped_lock(this->vtables_lock);
				const auto emplace_result = this->vtables.emplace(evo::copy(vtable_id), pir_id);
				evo::debugAssert(emplace_result.second, "This vtable id was already added to PIR lower");
				this->reverse_vtables.emplace(pir_id, std::move(vtable_id));
			}

			[[nodiscard]] auto get_vtable(const VTableID& vtable_id) -> pir::GlobalVar::ID {
				const auto lock = std::scoped_lock(this->vtables_lock);
				evo::debugAssert(this->vtables.contains(vtable_id), "Doesn't have this vtable");
				return this->vtables.at(vtable_id);
			}



			auto create_single_method_vtable(VTableID&& single_method_vtable_id, pir::Function::ID pir_id) -> void {
				const auto lock = std::scoped_lock(this->single_method_vtables_lock);
				const auto emplace_result = this->single_method_vtables.emplace(
					evo::copy(single_method_vtable_id), pir_id
				);
				evo::debugAssert(emplace_result.second, "This single_method_vtable id was already added to PIR lower");
				this->reverse_single_method_vtables.emplace(pir_id, std::move(single_method_vtable_id));
			}

			[[nodiscard]] auto get_single_method_vtable(const VTableID& single_method_vtable_id) -> pir::Function::ID {
				const auto lock = std::scoped_lock(this->single_method_vtables_lock);
				evo::debugAssert(
					this->single_method_vtables.contains(single_method_vtable_id),
					"Doesn't have this single-method vtable"
				);
				return this->single_method_vtables.at(single_method_vtable_id);
			}



			auto create_interface(BaseType::Interface::ID interface_id, auto&&... interface_info_args) -> void {
				const auto lock = std::scoped_lock(this->interfaces_lock);
				const auto emplace_result = this->interfaces.emplace(
					interface_id,
					&this->interfaces_info_alloc.emplace_back(
						std::forward<decltype(interface_info_args)>(interface_info_args)...
					)
				);
				evo::debugAssert(emplace_result.second, "This interface id was already added to PIR lower");
			}

			[[nodiscard]] auto get_interface(BaseType::Interface::ID interface_id) -> InterfaceInfo& {
				const auto lock = std::scoped_lock(this->interfaces_lock);
				evo::debugAssert(this->interfaces.contains(interface_id), "Doesn't have this interface");
				return *this->interfaces.at(interface_id);
			}


			auto get_or_create_meta_basic_type(
				TypeInfo::ID id, pir::Module& module, std::string&& type_name, pir::Type pir_type
			) -> pir::meta::BasicType::ID {
				const auto value_handle = this->meta_basic_types.get(id);
				if(value_handle.needsToBeSet() == false){ return value_handle.getValue(); }

				return value_handle.emplaceValue(
					module.createMetaBasicType(std::string(type_name), std::string(type_name), pir_type)
				);
			}


			[[nodiscard]] auto get_or_create_meta_pointer_qualified_type(
				TypeInfo::ID id,
				pir::Module& module,
				std::string&& type_name,
				std::optional<pir::meta::Type> qualee_type,
				pir::meta::QualifiedType::Qualifier qualifier
			) -> pir::meta::QualifiedType::ID {
				evo::debugAssert(
					qualifier == pir::meta::QualifiedType::Qualifier::POINTER
						|| qualifier == pir::meta::QualifiedType::Qualifier::MUT_POINTER,
					"Must be a pointer qualifier"
				);

				const auto value_handle = this->meta_pointer_qualified_types.get(id);
				if(value_handle.needsToBeSet() == false){ return value_handle.getValue(); }

				return value_handle.emplaceValue(
					module.createMetaQualifiedType(
						std::string(type_name), std::string(type_name), qualee_type, qualifier
					)
				);
			}


			[[nodiscard]] auto get_or_create_meta_reference_qualified_type(
				TypeInfo::ID id,
				pir::Module& module,
				std::string&& type_name,
				pir::meta::Type qualee_type,
				pir::meta::QualifiedType::Qualifier qualifier
			) -> pir::meta::QualifiedType::ID {
				evo::debugAssert(
					qualifier == pir::meta::QualifiedType::Qualifier::REFERENCE
						|| qualifier == pir::meta::QualifiedType::Qualifier::MUT_REFERENCE,
					"Must be a reference qualifier"
				);

				const auto value_handle = this->meta_reference_qualified_types.get(id);
				if(value_handle.needsToBeSet() == false){ return value_handle.getValue(); }

				return value_handle.emplaceValue(
					module.createMetaQualifiedType(
						std::string(type_name), std::string(type_name), qualee_type, qualifier
					)
				);
			}




			[[nodiscard]] auto get_or_create_meta_array_type(
				BaseType::Array::ID id,
				pir::Module& module,
				const TypeManager& type_manager,
				const Context& context,
				pir::Type array_type,
				pir::meta::Type element_type,
				evo::SmallVector<uint64_t>&& dimensions
			) -> pir::meta::ArrayType::ID {
				const auto value_handle = this->meta_array_types.get(id);
				if(value_handle.needsToBeSet() == false){ return value_handle.getValue(); }

				return value_handle.emplaceValue(
					module.createMetaArrayType(
						type_manager.printType(BaseType::ID(id), context),
						array_type,
						element_type,
						std::move(dimensions)
					)
				);
			}




			auto create_meta_union(BaseType::Union::ID union_id, pir::meta::Type union_type_id) -> void {
				const auto lock = std::scoped_lock(this->meta_union_types_lock);
				this->meta_union_types.emplace(union_id, union_type_id);
			}

			[[nodiscard]] auto get_meta_union(BaseType::Union::ID union_id) const -> pir::meta::Type {
				const auto lock = std::scoped_lock(this->meta_union_types_lock);
				return this->meta_union_types.at(union_id);
			}

			[[nodiscard]] auto has_meta_union(BaseType::Union::ID union_id) const -> bool {
				const auto lock = std::scoped_lock(this->meta_union_types_lock);
				return this->meta_union_types.contains(union_id);
			}



			auto create_meta_forward_decl_struct(BaseType::Struct::ID struct_id, pir::meta::Type forward_decl_struct)
			-> void {
				const auto lock = std::scoped_lock(this->meta_forward_decl_structs_lock);
				this->meta_forward_decl_structs.emplace(struct_id, forward_decl_struct);
			}

			[[nodiscard]] auto get_meta_forward_decl_struct(BaseType::Struct::ID struct_id) const -> pir::meta::Type {
				const auto lock = std::scoped_lock(this->meta_forward_decl_structs_lock);
				return this->meta_forward_decl_structs.at(struct_id);
			}

			[[nodiscard]] auto has_meta_forward_decl_struct(BaseType::Struct::ID struct_id) const -> bool {
				const auto lock = std::scoped_lock(this->meta_forward_decl_structs_lock);
				return this->meta_forward_decl_structs.contains(struct_id);
			}




			[[nodiscard]] auto get_string_literal_id() -> uint64_t {
				return this->num_string_literals.fetch_add(1);
			}

			[[nodiscard]] auto get_byte_array_id() -> uint64_t {
				return this->num_byte_arrays.fetch_add(1);
			}

			[[nodiscard]] auto get_global_aggregate_id() -> uint64_t {
				return this->num_global_aggregates.fetch_add(1);
			}

			[[nodiscard]] auto get_addr_of_comptime_id() -> uint64_t {
				return this->num_addr_of_comptimes.fetch_add(1);
			}

			[[nodiscard]] auto get_comptime_unwrap_value_id() -> uint64_t {
				return this->comptime_unwrap_values.fetch_add(1);
			}

			[[nodiscard]] auto get_meta_subscope_id() -> uint64_t {
				return this->num_meta_subscopes.fetch_add(1);
			}


				
			[[nodiscard]] auto get_builtin_meta_file(pir::Module& module) -> pir::meta::File::ID {
				const auto lock = std::scoped_lock(this->builtin_meta_file_lock);

				if(this->builtin_meta_file.has_value() == false){
					this->builtin_meta_file = module.createMetaFile(
						"PTHR.file-builtin",
						"",
						pir::meta::Language::PANTHER,
						std::format("PCIT-CPP v{}", core::VERSION)
					);
				}
				
				return *this->builtin_meta_file;
			}



		private:
			Config config;


			std::optional<PIRType> interface_ptr_type = std::nullopt;
			mutable evo::SpinLock interface_ptr_type_lock{};

			evo::StepVector<RuntimeInterfaceImplInfo> runtime_interface_impls{};
			mutable evo::SpinLock runtime_interface_impls_lock{};


			core::MapAlloc<BaseType::ArrayRef::ID, PIRType> array_ref_type_infos{};

			core::MapAlloc<BaseType::Struct::ID, pir::Type> structs{}; // access directly from SemaToPIR

			core::MapAlloc<BaseType::Union::ID, pir::Type> unions{}; // access directly from SemaToPIR

			std::unordered_map<sema::GlobalVar::ID, pir::GlobalVar::ID> global_vars{};
			std::unordered_map<pir::GlobalVar::ID, sema::GlobalVar::ID> reverse_global_vars{};
			mutable evo::SpinLock global_vars_lock{};

			core::MapAlloc<std::string_view, pir::GlobalVar::ID> unique_string_map{};
			std::unordered_map<sema::StringValue::ID, pir::GlobalVar::ID> global_strings{};
			std::unordered_map<pir::GlobalVar::ID, sema::StringValue::ID> reverse_global_strings{};
			mutable evo::SpinLock global_strings_lock{};


			std::unordered_map<sema::Expr, pir::GlobalVar::ID> comptime_buffers{};
			std::unordered_map<pir::GlobalVar::ID, sema::Expr> reverse_comptime_buffers{};
			mutable evo::SpinLock comptime_buffers_lock{};


			core::MapAlloc<sema::Func::ID, FuncInfo> func_infos{};
			core::MapAlloc<BaseType::Function::ID, FuncTypeInfo> func_type_infos{};

			std::unordered_set<std::string> extern_funcs{};
			mutable evo::SpinLock extern_funcs_lock{};

			std::unordered_map<pir::Function::ID, sema::Func::ID> func_ptr_map{};
			mutable evo::SpinLock func_ptr_map_lock{};


			JITBuildFuncs jit_build_funcs{};
			ComptimeExecutionEngineFuncs comptime_execution_engine_funcs{};

			std::unordered_map<VTableID, pir::GlobalVar::ID> vtables{};
			std::unordered_map<pir::GlobalVar::ID, VTableID> reverse_vtables{};
			mutable evo::SpinLock vtables_lock{};

			std::unordered_map<VTableID, pir::Function::ID> single_method_vtables{};
			std::unordered_map<pir::Function::ID, VTableID> reverse_single_method_vtables{};
			mutable evo::SpinLock single_method_vtables_lock{};

			evo::StepVector<InterfaceInfo> interfaces_info_alloc{};
			std::unordered_map<BaseType::Interface::ID, InterfaceInfo*> interfaces{};
			mutable evo::SpinLock interfaces_lock{};

			std::unordered_map<const TypeInfo*, pir::Type> optional_types{};
			mutable evo::SpinLock optional_types_lock{};

			std::atomic<uint64_t> num_string_literals = 0;
			std::atomic<uint64_t> num_byte_arrays = 0;
			std::atomic<uint64_t> num_global_aggregates = 0;
			std::atomic<uint64_t> num_addr_of_comptimes = 0;
			std::atomic<uint64_t> comptime_unwrap_values = 0;
			std::atomic<uint64_t> num_meta_subscopes = 0;


			core::MapAlloc<TypeInfo::ID, pir::meta::BasicType::ID> meta_basic_types{};
			core::MapAlloc<TypeInfo::ID, pir::meta::QualifiedType::ID> meta_pointer_qualified_types{};
			core::MapAlloc<TypeInfo::ID, pir::meta::QualifiedType::ID> meta_reference_qualified_types{};
			core::MapAlloc<BaseType::Array::ID, pir::meta::ArrayType::ID> meta_array_types{};

			core::MapAlloc<BaseType::Enum::ID, pir::meta::Type> meta_enum_types{}; // access directly from SemaToPIR

			std::unordered_map<BaseType::Union::ID, pir::meta::Type> meta_union_types{};
			mutable evo::SpinLock meta_union_types_lock{};

			std::unordered_map<BaseType::Struct::ID, pir::meta::Type> meta_forward_decl_structs{};
			mutable evo::SpinLock meta_forward_decl_structs_lock{};

			std::optional<pir::meta::File::ID> builtin_meta_file{};
			mutable evo::SpinLock builtin_meta_file_lock{};



			friend class SemaToPIR;
	};


}

