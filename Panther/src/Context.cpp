////////////////////////////////////////////////////////////////////////////////////
//                                                                                //
// Part of PCIT-CPP, under the Apache License v2.0 with LLVM and PCIT exceptions. //
// You may not use this file except in compliance with the License.               //
// See `https://github.com/PCIT-Project/PCIT-CPP/blob/main/LICENSE`for info.      //
//                                                                                //
////////////////////////////////////////////////////////////////////////////////////


#include "../include/Context.hpp"

#include <filesystem>
namespace fs = std::filesystem;

#include "./tokens/Tokenizer.hpp"
#include "./AST/Parser.hpp"
#include "./symbol_proc/SymbolProcBuilder.hpp"
#include "./sema/SemanticAnalyzer.hpp"
#include "../src/sema_to_pir/SemaToPIR.hpp"
#include "../../PIR/include/getDefaultDebugger.hpp"
#include "../../PIR/include/ExecutionEngineDebuggerInterface.hpp"
#include "./sema/ScopeLevel.hpp"

#include <PIR.hpp>

#include <clang_interface.hpp>
#include <llvm_interface.hpp>


#if defined(EVO_COMPILER_MSVC)
	#pragma warning(default : 4062)
#endif



namespace pcit::panther{


	class PantherVMContextLookup{
		public:
			PantherVMContextLookup() = default;
			~PantherVMContextLookup() = default;

			auto set_main_thread() -> void {
				if(this->main_thread_id.has_value()){ return; }
				this->main_thread_id = std::this_thread::get_id();
			}

			[[nodiscard]] auto get_current_context() -> PantherVMContext& {
				const std::thread::id current_thread_id = std::this_thread::get_id();

				if(current_thread_id == *this->main_thread_id){
					return *this->main_thread_contexts.top();

				}else{
					const auto lock = std::scoped_lock(this->thread_contexts_lock);
					return *this->thread_contexts.at(current_thread_id);
				}
			}

			auto push_main_thread_context(PantherVMContext* context) -> void {
				this->main_thread_contexts.push(context);
			}

			auto pop_main_thread_context() -> void {
				this->main_thread_contexts.pop();
			}

			auto set_child_thread_context(PantherVMContext* context) -> void {
				const std::thread::id current_thread_id = std::this_thread::get_id();

				const auto lock = std::scoped_lock(this->thread_contexts_lock);
				this->thread_contexts.insert_or_assign(current_thread_id, context);
			}
	
		private:
			std::stack<PantherVMContext*, evo::SmallVector<PantherVMContext*, 16>> main_thread_contexts{};
			std::optional<std::thread::id> main_thread_id{};

			std::unordered_map<std::thread::id, PantherVMContext*> thread_contexts{};
			evo::SpinLock thread_contexts_lock{};
	};


	static PantherVMContextLookup panther_vm_context_lookup = PantherVMContextLookup{};
	


	//////////////////////////////////////////////////////////////////////
	// path helpers

	[[nodiscard]] static auto path_exitsts(const fs::path& path) -> bool {
		auto ec = std::error_code();
		return std::filesystem::exists(path, ec) && (ec.value() == 0);
	}

	[[nodiscard]] static auto path_is_pthr_file(const fs::path& path) -> bool {
		return path_exitsts(path) && path.extension() == ".pthr";
	}

	[[nodiscard]] static auto create_absolute_path(const fs::path& path, const fs::path& base_path) -> fs::path {
		return (base_path / path).lexically_normal();
	}


	//////////////////////////////////////////////////////////////////////
	// misc

	auto Context::NumThreads::optimalMulti() -> NumThreads {
		return NumThreads(uint32_t(core::ThreadPool<Task>::optimalNumThreads()));
	}



	//////////////////////////////////////////////////////////////////////
	// build targets


	auto Context::tokenize() -> evo::Result<> {
		if(this->files_to_load.empty()){
			this->emitError("No target files given", Diagnostic::Location::NONE);
			return evo::resultError;
		}


		this->started_any_target = true;

		const auto worker = [&](Task& task) -> evo::Result<> {
			this->tokenize_impl(std::move(task.as<FileToLoad>().path), task.as<FileToLoad>().package_id);
			return evo::Result<>();
		};

		if(this->_config.numThreads.isMulti()){
			auto local_work_manager = core::ThreadPool<Task>();

			auto tasks = evo::SmallVector<Task>();
			for(FileToLoad& file_to_load : this->files_to_load){
				tasks.emplace_back(std::move(file_to_load));
			}

			local_work_manager.startup(this->_config.numThreads.getNum());
			local_work_manager.work(std::move(tasks), worker);
			local_work_manager.waitUntilDoneWorking();
			local_work_manager.shutdown();

		}else{
			auto local_work_manager = core::SingleThreadedWorkQueue<Task>(worker);

			for(FileToLoad& file_to_load : this->files_to_load){
				local_work_manager.addTask(std::move(file_to_load));
			}

			this->files_to_load.clear();

			local_work_manager.run();
		}

		return evo::Result<>::fromBool(this->num_errors == 0);
	}



	auto Context::parse() -> evo::Result<> {
		if(this->files_to_load.empty()){
			this->emitError("No target files given", Diagnostic::Location::NONE);
			return evo::resultError;
		}

		this->started_any_target = true;

		const auto worker = [&](Task& task) -> evo::Result<> {
			this->parse_impl(std::move(task.as<FileToLoad>().path), task.as<FileToLoad>().package_id);
			return evo::Result<>();
		};

		if(this->_config.numThreads.isMulti()){
			auto local_work_manager = core::ThreadPool<Task>();

			auto tasks = evo::SmallVector<Task>();
			for(FileToLoad& file_to_load : this->files_to_load){
				tasks.emplace_back(std::move(file_to_load));
			}

			local_work_manager.startup(this->_config.numThreads.getNum());
			local_work_manager.work(std::move(tasks), worker);
			local_work_manager.waitUntilDoneWorking();
			local_work_manager.shutdown();

		}else{
			auto local_work_manager = core::SingleThreadedWorkQueue<Task>(worker);

			for(FileToLoad& file_to_load : this->files_to_load){
				local_work_manager.addTask(std::move(file_to_load));
			}

			this->files_to_load.clear();

			local_work_manager.run();
		}

		return evo::Result<>::fromBool(this->num_errors == 0);
	}


	auto Context::buildSymbolProcs() -> evo::Result<> {
		if(this->files_to_load.empty()){
			this->emitError("No target files given", Diagnostic::Location::NONE);
			return evo::resultError;
		}

		this->started_any_target = true;

		const auto worker = [&](Task& task) -> evo::Result<> {
			this->build_symbol_procs_impl(
				std::move(task.as<FileToLoad>().path), task.as<FileToLoad>().package_id
			);
			return evo::Result<>();
		};

		if(this->_config.numThreads.isMulti()){
			auto local_work_manager = core::ThreadPool<Task>();

			auto tasks = evo::SmallVector<Task>();
			for(FileToLoad& file_to_load : this->files_to_load){
				tasks.emplace_back(std::move(file_to_load));
			}

			local_work_manager.startup(this->_config.numThreads.getNum());
			local_work_manager.work(std::move(tasks), worker);
			local_work_manager.waitUntilDoneWorking();

			evo::debugAssert(
				this->files_to_load.size() == this->source_manager.size(),
				"Wrong number of files (expected {}, got {})",
				this->files_to_load.size(),
				this->source_manager.size()
			);

			local_work_manager.shutdown();

		}else{
			auto local_work_manager = core::SingleThreadedWorkQueue<Task>(worker);

			for(FileToLoad& file_to_load : this->files_to_load){
				local_work_manager.addTask(std::move(file_to_load));
			}

			this->files_to_load.clear();

			local_work_manager.run();
		}

		return evo::Result<>::fromBool(this->num_errors == 0);
	}


	[[nodiscard]] static auto clang_type_to_panther_type(
		clangint::Type clang_type,
		TypeManager& type_manager,
		const std::unordered_map<std::string, BaseType::ID>& type_map
	) -> std::optional<TypeInfo::VoidableID> {

		auto base_type_id = std::optional<BaseType::ID>();

		if(clang_type.baseType.is<clangint::BaseType::Primitive>()){
			switch(clang_type.baseType.as<clangint::BaseType::Primitive>()){
				break; case clangint::BaseType::Primitive::VOID: return TypeInfo::VoidableID::Void();

				break; case clangint::BaseType::Primitive::ISIZE: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_ISIZE);

				break; case clangint::BaseType::Primitive::I8: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_I_N, 8);

				break; case clangint::BaseType::Primitive::I16: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_I_N, 16);

				break; case clangint::BaseType::Primitive::I32: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_I_N, 32);

				break; case clangint::BaseType::Primitive::I64: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_I_N, 64);

				break; case clangint::BaseType::Primitive::I128: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_I_N, 128);

				break; case clangint::BaseType::Primitive::USIZE: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_USIZE);

				break; case clangint::BaseType::Primitive::UI8: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 8);

				break; case clangint::BaseType::Primitive::UI16: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 16);

				break; case clangint::BaseType::Primitive::UI32: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32);

				break; case clangint::BaseType::Primitive::UI64: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 64);

				break; case clangint::BaseType::Primitive::UI128: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 128);

				break; case clangint::BaseType::Primitive::F16: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_F16);

				break; case clangint::BaseType::Primitive::F32: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_F32);

				break; case clangint::BaseType::Primitive::F64: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_F64);

				break; case clangint::BaseType::Primitive::F80: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_F80);

				break; case clangint::BaseType::Primitive::F128: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_F128);

				break; case clangint::BaseType::Primitive::BYTE: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_BYTE);

				break; case clangint::BaseType::Primitive::BOOL: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_BOOL);

				break; case clangint::BaseType::Primitive::CHAR: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_CHAR);

				break; case clangint::BaseType::Primitive::RAWPTR: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_RAWPTR);

				break; case clangint::BaseType::Primitive::C_SHORT: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_C_WCHAR);

				break; case clangint::BaseType::Primitive::C_WCHAR: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_C_SHORT);

				break; case clangint::BaseType::Primitive::C_USHORT: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_C_USHORT);

				break; case clangint::BaseType::Primitive::C_INT: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_C_INT);

				break; case clangint::BaseType::Primitive::C_UINT: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_C_UINT);

				break; case clangint::BaseType::Primitive::C_LONG: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_C_LONG);

				break; case clangint::BaseType::Primitive::C_ULONG: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_C_ULONG);

				break; case clangint::BaseType::Primitive::C_LONG_LONG: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_C_LONG_LONG);

				break; case clangint::BaseType::Primitive::C_ULONG_LONG: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_C_ULONG_LONG);

				break; case clangint::BaseType::Primitive::C_LONG_DOUBLE: 
					base_type_id = type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_C_LONG_DOUBLE);

				break; case clangint::BaseType::Primitive::UNKNOWN: return std::nullopt;
			}

		}else if(clang_type.baseType.is<clangint::BaseType::NamedDecl>()){
			const std::string& decl_name = clang_type.baseType.as<clangint::BaseType::NamedDecl>().name;

			const auto find = type_map.find(decl_name);
			if(find == type_map.end()){ return std::nullopt; }

			base_type_id = find->second;

		}else{
			evo::debugAssert(clang_type.baseType.is<clangint::BaseType::Function>(), "Unsupported clangint::BaseType");

			const clangint::BaseType::Function& func_type = clang_type.baseType.as<clangint::BaseType::Function>();

			auto params = evo::SmallVector<BaseType::Function::Param>();
			auto return_types = evo::SmallVector<TypeInfo::VoidableID>();
			auto error_types = evo::SmallVector<TypeInfo::VoidableID>();

			params.reserve(func_type.getParamTypes().size());
			for(const clangint::Type& param_type : func_type.getParamTypes()){
				const std::optional<TypeInfo::VoidableID> panther_type = 
					clang_type_to_panther_type(param_type, type_manager, type_map);
				if(panther_type.has_value() == false){ return std::nullopt; }

				// TODO(FUTURE): why when including windows.h is this needed
				if(panther_type->isVoid()){ return std::nullopt; }

				params.emplace_back(panther_type->asTypeID(), BaseType::Function::Param::Kind::C);
			}

			const std::optional<TypeInfo::VoidableID> return_panther_type = 
				clang_type_to_panther_type(func_type.getReturnType(), type_manager, type_map);
			if(return_panther_type.has_value() == false){ return std::nullopt; }

			return_types.emplace_back(*return_panther_type);

			base_type_id = type_manager.getOrCreateFunction(
				BaseType::Function(
					std::move(params),
					std::move(return_types),
					std::move(error_types),
					BaseType::Function::Attributes{
						.isComptime        = false,
						.isRuntime         = true,
						.isUnsafe          = true,
						.isNoReturn        = false,
						.callingConvention = pir::CallingConvention::C,
						.abi               = BaseType::Function::ABI::C,
					},
					false,
					false
				)
			);
		}


		auto qualifiers = evo::SmallVector<TypeInfo::Qualifier>();

		for(const clangint::Type::Qualifier& qualifier : clang_type.qualifiers){
			switch(qualifier){
				break; case clangint::Type::Qualifier::POINTER:
					qualifiers.emplace_back(true, !clang_type.isConst, false, true);

				break; case clangint::Type::Qualifier::CONST_POINTER:
					qualifiers.emplace_back(true, false, false, true);

				break; case clangint::Type::Qualifier::L_VALUE_REFERENCE:
					qualifiers.emplace_back(true, !clang_type.isConst, false, false);

				break; case clangint::Type::Qualifier::R_VALUE_REFERENCE:
					qualifiers.emplace_back(true, !clang_type.isConst, false, false);
			}
		}


		return TypeInfo::VoidableID(type_manager.getOrCreateTypeInfo(TypeInfo(*base_type_id, std::move(qualifiers))));
	}




	auto Context::analyzeSemantics() -> evo::Result<> {
		this->started_any_target = true;

		if(this->buildSymbolProcs().isError()){ return evo::resultError; }

		if(this->type_manager.primitivesInitialized() == false){
			this->type_manager.initPrimitives();
			this->init_intrinsic_infos();
		}

		

		if(this->execution_engine.isInitialized() == false){
			const evo::Expected<void, evo::SmallVector<std::string>> execution_engine_init_result = 
				this->execution_engine.init(pir::ExecutionEngine::InitConfig{
					.allowDefaultSymbolLinking = false,
				});

			if(execution_engine_init_result.has_value() == false){
				auto infos = evo::SmallVector<Diagnostic::Info>();
				for(const std::string& error : execution_engine_init_result.error()){
					infos.emplace_back(std::format("Message from LLVM: \"{}\"", error));
				}

				this->emitError(
					"Error trying to initalize PIR ExecutionEngine", Diagnostic::Location::NONE, std::move(infos)
				);
				return evo::resultError;
			}

			if(this->_config.useInterpreterDebugger){
				this->execution_engine.setDebugger(
					[&](pir::ExecutionEngineDebuggerInterface& debugger, const pir::Module& module)
					-> evo::Expected<core::GenericValue, pir::ExecutionEngineExecutor::FuncRunError::Code> {
						const auto lock = std::scoped_lock(this->diagnostic_callback_mutex);
						return pir::getDefaultDebugger()(debugger, module);
					}
				);
			}

			this->init_comptime_execution_engine_funcs();

			panther_vm_context_lookup.set_main_thread();
		}

			
		if(this->compileOtherLangHeaders().isError()){ return evo::resultError; }


		const std::string producer_name = std::format("PCIT-CPP v{}", core::VERSION);

		for(const Source::ID& source_id : this->source_manager.getSourceIDRange()){
			Source& source = this->source_manager[source_id];
			const Source::Package& source_package = this->source_manager.getPackage(source.getPackageID());

			source.sema_scope_id = this->sema_buffer.getScopeManager().createScope();
			this->sema_buffer.getScopeManager().getScope(*source.sema_scope_id)
				.pushLevel(this->sema_buffer.getScopeManager().createLevel(source_package.warn));

			source.is_ready_for_sema = true;

			if(this->_config.includeDebugInfo){
				source.pir_file_id =  this->pir_module.createMetaFile(
					std::format("PTHR.file-{}", source_id.get()),
					source.getPath().string(),
					pir::meta::Language::PANTHER,
					evo::copy(producer_name)
				);
			}
		}

		const auto worker = [&](Task& task_variant) -> evo::Result<> {
			task_variant.visit([&](auto& task) -> void {
				using TaskType = std::decay_t<decltype(task)>;

				if constexpr(std::is_same<TaskType, FileToLoad>()){
					evo::debugFatalBreak("Should never hit this task");

				}else if constexpr(std::is_same<TaskType, CHeaderToLoad>()){
					evo::debugFatalBreak("Should never hit this task");

				}else if constexpr(std::is_same<TaskType, CPPHeaderToLoad>()){
					evo::debugFatalBreak("Should never hit this task");

				}else if constexpr(std::is_same<TaskType, SymbolProc::ID>()){
					analyze_semantics(*this, task);

				}else{
					static_assert(false, "Unsupported task type");
				}
			});

			return evo::Result<>::fromBool(!this->hasHitFailCondition());
		};


		auto setup_tasks = [this](auto& work_manager_inst) -> void {
			for(uint32_t i = 0; const SymbolProc& symbol_proc : this->symbol_proc_manager.iterSymbolProcs()){
				EVO_DEFER([&](){ i += 1; });

				if(symbol_proc.isReadyToBeAddedToWorkQueue()){
					if(symbol_proc.isPriority()){
						work_manager_inst.addPriorityTask(SymbolProc::ID(i));
					}else{
						work_manager_inst.addTask(SymbolProc::ID(i));
					}

					this->symbol_proc_manager.getSymbolProc(SymbolProc::ID(i)).setStatusInQueue();
				}
			}
		};


		if(this->_config.numThreads.isMulti()){
			auto& work_manager_inst = this->work_manager.emplace<core::ThreadQueue<Task>>(worker);

			setup_tasks(work_manager_inst);

			work_manager_inst.startup(this->_config.numThreads.getNum());
			work_manager_inst.waitUntilDoneWorking();

			#if defined(PCIT_CONFIG_DEBUG)
				for(size_t i = 0; i < 100; i+=1){
					std::this_thread::yield();
					if(this->symbol_proc_manager.allProcsDone()){ break; }
					if(this->num_errors > 0 || this->encountered_fatal){ break; }

					evo::debugAssert(work_manager_inst.isWorking() == false, "Thought was done working, was not...");
				}

			#else
				// This just in case - there seems to be a race condition in `waitUntilDoneWorking`
				while(
					work_manager_inst.isWorking()
					&& this->symbol_proc_manager.allProcsDone() == false
					&& this->num_errors == 0
					&& this->encountered_fatal == false
				){
					std::this_thread::yield();
					work_manager_inst.waitUntilDoneWorking();
				}

			#endif

			work_manager_inst.shutdown();

		}else{
			auto& work_manager_inst = this->work_manager.emplace<core::SingleThreadedWorkQueue<Task>>(worker);

			setup_tasks(work_manager_inst);

			work_manager_inst.run();
		}




		if(this->symbol_proc_manager.notAllProcsDone() && this->num_errors == 0){
			if(this->symbol_proc_manager.numBuiltinSymbolsWaitedOn() != 0){
				std::string message = [&]() -> std::string {
					if(this->symbol_proc_manager.numBuiltinSymbolsWaitedOn() == 1){
						return std::format(
							"Missing definition of {} builtin symbols that is required by target source code",
							this->symbol_proc_manager.numBuiltinSymbolsWaitedOn()
						);

					}else{
						return "Missing definition of builtin symbol that is required by target source code";
					}
				}();

				auto infos = evo::SmallVector<Diagnostic::Info>();

				infos.emplace_back(
					"Either include the Panther standard library or define the following builtin symbols:"
				);
				for(
					size_t i = 0;
					const SymbolProcManager::BuiltinSymbolInfo& builtin_symbol_info 
					: this->symbol_proc_manager.builtin_symbols
				){
					EVO_DEFER([&](){ i += 1; });
					if(builtin_symbol_info.waited_on_by.empty()){ continue; }

					switch(SymbolProc::BuiltinSymbolKind(i)){
						break; case SymbolProc::BuiltinSymbolKind::PANIC:
							infos.emplace_back("\t> panic");
						
						break; case SymbolProc::BuiltinSymbolKind::ARRAY_ITERABLE:
							infos.emplace_back("\t> array.IIterable");
						
						break; case SymbolProc::BuiltinSymbolKind::ARRAY_ITERABLE_RT:
							infos.emplace_back("\t> array.IIterableRT");

						break; case SymbolProc::BuiltinSymbolKind::ARRAY_ITERABLE_CT:
							infos.emplace_back("\t> array.IIterableCT");
						
						break; case SymbolProc::BuiltinSymbolKind::ARRAY_REF_ITERABLE_REF:
							infos.emplace_back("\t> arrayRef.IIterableRef");
						
						break; case SymbolProc::BuiltinSymbolKind::ARRAY_REF_ITERABLE_REF_RT:
							infos.emplace_back("\t> arrayRef.IIterableRefRT");

						break; case SymbolProc::BuiltinSymbolKind::ARRAY_REF_ITERABLE_REF_CT:
							infos.emplace_back("\t> arrayRef.IIterableRefCT");
						
						break; case SymbolProc::BuiltinSymbolKind::ARRAY_MUT_REF_ITERABLE_MUT_REF:
							infos.emplace_back("\t> arrayMutRef.IIterableMutRef");
						
						break; case SymbolProc::BuiltinSymbolKind::ARRAY_MUT_REF_ITERABLE_MUT_REF_RT:
							infos.emplace_back("\t> arrayMutRef.IIterableMutRefRT");

						break; case SymbolProc::BuiltinSymbolKind::ARRAY_MUT_REF_ITERABLE_MUT_REF_CT:
							infos.emplace_back("\t> arrayMutRef.IIterableMutRefCT");
					}
				}
					
				this->emitError(std::move(message), Diagnostic::Location::NONE, std::move(infos));

			}else{
				auto infos = evo::SmallVector<Diagnostic::Info>();

				infos.emplace_back(
					std::format(
						"{}/{} symbols were completed ({} not completed, {} suspended)",
						this->symbol_proc_manager.numProcs() - this->symbol_proc_manager.numProcsNotDone(),
						this->symbol_proc_manager.numProcs(),
						this->symbol_proc_manager.numProcsNotDone(),
						this->symbol_proc_manager.numProcsSuspended()
					)
				);

				if(this->_config.numThreads.isMulti()){
					infos.emplace_back("This may be caused by the multi-threading during semantic analysis. "
								"Until a fix is made, try the single-threaded mode as it may be more stable.");
				}

				this->emitFatal("Stall detected while compiling", Diagnostic::Location::NONE, std::move(infos));

				#if defined(PCIT_CONFIG_DEBUG)
					evo::log::debug(
						"For pretty print version of info in debugger, `context.symbol_proc_manager.debug_dump(0)`"
					);

					// this->symbol_proc_manager.debug_dump(false);
					this->symbol_proc_manager.debug_dump(0);

					evo::breakpoint(); // not temporary debugging
				#endif
			}

			return evo::resultError;
		}

		
		return evo::Result<>::fromBool(this->num_errors == 0);
	}



	auto Context::compileOtherLangHeaders() -> evo::Result<> {
		const auto worker = [&](Task& task_variant) -> evo::Result<> {
			task_variant.visit([&](auto& task) -> void {
				using TaskType = std::decay_t<decltype(task)>;

				if constexpr(std::is_same<TaskType, FileToLoad>()){
					evo::debugFatalBreak("Should never hit this task");

				}else if constexpr(std::is_same<TaskType, CHeaderToLoad>()){
					this->analyze_c_family_header_impl(
						std::move(task.path),
						std::move(task.system_include_directories),
						std::move(task.include_directories),
						task.add_includes_to_pub_api,
						false
					);

				}else if constexpr(std::is_same<TaskType, CPPHeaderToLoad>()){
					this->analyze_c_family_header_impl(
						std::move(task.path),
						std::move(task.system_include_directories),
						std::move(task.include_directories),
						task.add_includes_to_pub_api,
						true
					);

				}else if constexpr(std::is_same<TaskType, SymbolProc::ID>()){
					evo::debugFatalBreak("Should never hit this task");

				}else{
					static_assert(false, "Unsupported task type");
				}
			});

			return evo::Result<>::fromBool(!this->hasHitFailCondition());
		};

		if(this->_config.numThreads.isMulti()){

			auto tasks = evo::SmallVector<Task>();
			for(CHeaderToLoad& c_header_to_load : this->c_headers_to_load){
				tasks.emplace_back(std::move(c_header_to_load));
			}
			for(CPPHeaderToLoad& cpp_header_to_load : this->cpp_headers_to_load){
				tasks.emplace_back(std::move(cpp_header_to_load));
			}

			if(tasks.empty() == false){
				auto local_work_manager = core::ThreadPool<Task>();

				local_work_manager.startup(this->_config.numThreads.getNum());
				local_work_manager.work(std::move(tasks), worker);
				local_work_manager.waitUntilDoneWorking();
				local_work_manager.shutdown();
			}

		}else{
			auto local_work_manager = core::SingleThreadedWorkQueue<Task>(worker);

			for(CHeaderToLoad& c_header_to_load : this->c_headers_to_load){
				local_work_manager.addTask(std::move(c_header_to_load));
			}
			for(CPPHeaderToLoad& cpp_header_to_load : this->cpp_headers_to_load){
				local_work_manager.addTask(std::move(cpp_header_to_load));
			}

			this->files_to_load.clear();

			local_work_manager.run();
		}

		this->c_headers_to_load.clear();
		this->cpp_headers_to_load.clear();

		return evo::Result<>::fromBool(this->num_errors == 0);
	}





	auto Context::lowerToPIR() -> evo::Result<> {
		if(this->_config.compilerMode == Config::CompilerMode::BUILD){
			this->sema_to_pir_data.createJITBuildFuncDecls(this->pir_module);
		}

		if(this->expecting_entry && this->entry.load(std::memory_order::relaxed).has_value() == false){
			this->emitError("No function with the `#entry` attribute found", Diagnostic::Location::NONE);
			return evo::resultError;
		}

		if(this->expecting_panic && this->panic.has_value() == false){
			this->emitError("No function with the `#builtin(\"panic\")` attribute found", Diagnostic::Location::NONE);
			return evo::resultError;
		}

		auto pir_timer = this->timers.lower_to_pir_runtime.start();

		auto sema_to_pir = SemaToPIR(*this, this->pir_module, this->sema_to_pir_data);
		sema_to_pir.lowerRuntime();

		pir_timer.stop();

		if(this->_config.optMode != pir::OptMode::NONE){
			auto optimize_timer = this->timers.pir_optimize.start();

			unsigned num_threads = 0;
			if(this->_config.numThreads.isMulti()){
				num_threads = this->_config.numThreads.getNum();
			}

			auto pass_manager = pir::PassManager(this->pir_module, num_threads);
			pass_manager.addPass(pir::passes::removeUnusedStmts());
			pass_manager.addPass(pir::passes::instCombine());

			if(this->_config.numThreads.isMulti()){
				const evo::Result<> opt_result = pass_manager.run();
				if(opt_result.isError()){
					this->emitFatal("PIR optimization errored", Diagnostic::Location::NONE);
					return evo::resultError;
				}
				
			}else{
				pass_manager.runSingleThreaded();
			}

			optimize_timer.stop();
		}

		this->deinit_comptime_execution_engine_funcs();

		return evo::Result<>();
	}




	[[nodiscard]] static auto analyze_and_print_clang_diagnostics(
		const pcit::clangint::DiagnosticList& diagnostic_list,
		Context& context,
		SourceManager& source_manager,
		bool is_cpp,
		bool print_warnings
	) -> evo::Result<> {
		bool errored = false;

		for(size_t i = 0; i < diagnostic_list.diagnostics.size(); i+=1){
			const auto get_location = [&]() -> Diagnostic::Location {
				if(diagnostic_list.diagnostics[i].location.has_value()){
					pir::Module* debug_pir_module = nullptr;
					if(context.getConfig().includeDebugInfo){
						debug_pir_module = &context.getPIRModule();
					}

					return Diagnostic::Location(
						CFamilySource::Location(
							source_manager.getOrCreateCFamilySourceID(
								evo::copy(diagnostic_list.diagnostics[i].location->filePath), is_cpp, debug_pir_module
							).id,
							diagnostic_list.diagnostics[i].location->line,
							diagnostic_list.diagnostics[i].location->collumn
						)	
					);
				}else{
					return Diagnostic::Location::NONE;
				}
			};

			const Diagnostic::Location location = get_location();


			using ClangDiagnosticLevel = clangint::DiagnosticList::Diagnostic::Level;

			switch(diagnostic_list.diagnostics[i].level){
				case ClangDiagnosticLevel::FATAL: case ClangDiagnosticLevel::ERROR: {
					std::string message = "Clang: " + diagnostic_list.diagnostics[i].message;

					auto infos = evo::SmallVector<Diagnostic::Info>();
					while(
						i + 1 < diagnostic_list.diagnostics.size()
						&& diagnostic_list.diagnostics[i + 1].level == ClangDiagnosticLevel::NOTE
					){
						i += 1;
						infos.emplace_back("Note: " + diagnostic_list.diagnostics[i].message, get_location());
					}

					context.emitError(std::move(message), location, std::move(infos));
					errored = true;
				} break;

				case ClangDiagnosticLevel::WARNING: {
					std::string message = [&]() -> std::string {
						if(print_warnings){
							return "Clang: " + diagnostic_list.diagnostics[i].message;
						}else{
							return std::string();
						}
					}();

					auto infos = evo::SmallVector<Diagnostic::Info>();
					while(
						i + 1 < diagnostic_list.diagnostics.size()
						&& diagnostic_list.diagnostics[i + 1].level == ClangDiagnosticLevel::NOTE
					){
						i += 1;
						if(print_warnings){
							infos.emplace_back("Note: " + diagnostic_list.diagnostics[i].message, get_location());
						}
					}

					if(print_warnings){
						context.emitWarning(std::move(message), location, std::move(infos));
					}
				} break;

				case ClangDiagnosticLevel::REMARK: {
					// TODO(FUTURE): 
					evo::unimplemented("ClangDiagnosticLevel::REMARK");
				} break;

				case ClangDiagnosticLevel::NOTE: {
					evo::debugFatalBreak("Should have been consumed by a FATAL, ERROR, or WARNING");
				} break;

				case ClangDiagnosticLevel::IGNORED: {
					// TODO(FUTURE): 
					evo::unimplemented("ClangDiagnosticLevel::IGNORED");
				} break;
			}
		}

		return evo::Result<>::fromBool(!errored);
	}


	static auto get_clang_module(
		const CFamilySource& c_family_source,
		llvmint::LLVMContext& llvm_context,
		clangint::DiagnosticList& diagnostic_list,
		core::Target target,
		bool include_debug_info,
		Context& context,
		SourceManager& source_manager
	) -> evo::Result<llvm::Module*> {
		const auto opts = [&]() -> evo::Variant<clangint::COpts, clangint::CPPOpts> {
			if(c_family_source.isCPP()){
				return clangint::CPPOpts();
			}else{
				return clangint::COpts();
			}
		}();


		auto header_interface_str = std::format("#include \"{}\"\n", c_family_source.getPath().string());

		if(c_family_source.isCPP()){
			for(const std::string& func_name : c_family_source.getInlinedFuncNames()){
				header_interface_str +=
					std::format("auto __PTHR_inline_saver_{} = {};\n", func_name, func_name);
			}

		}else{
			for(const std::string& func_name : c_family_source.getInlinedFuncNames()){
				header_interface_str +=
					std::format("__auto_type __PTHR_inline_saver_{} = {};\n", func_name, func_name);
			}
		}


		evo::Result<llvm::Module*> clang_module = clangint::getSourceLLVM(
			"PTHR_CLANG_INLINE_INTERFACE",
			header_interface_str,
			opts,
			target,
			include_debug_info,
			llvm_context.native(),
			diagnostic_list,
			c_family_source.getSystemIncludeDirectories(),
			c_family_source.getIncludeDirectories()
		);

		if(clang_module.isError()){
			std::ignore = analyze_and_print_clang_diagnostics(
				diagnostic_list, context, source_manager, c_family_source.isCPP(), false
			);
			return evo::resultError;
		}

		if(analyze_and_print_clang_diagnostics(
			diagnostic_list, context, source_manager, c_family_source.isCPP(), false
		).isError()){
			return evo::resultError;
		}

		diagnostic_list.diagnostics.clear();
		return clang_module.value();
	}


	auto Context::runEntry(ExecutionMode exec_mode, bool allow_default_symbol_linking) -> evo::Result<uint8_t> {
		evo::debugAssert(
			this->_config.compilerMode == Config::CompilerMode::COMPILE_RUN
			|| this->_config.compilerMode == Config::CompilerMode::SCRIPT,
			"Must be in Mode::COMPILE_RUN or Mode::SCRIPT"
		);

		if(this->entry.load(std::memory_order::relaxed).has_value() == false){
			this->emitError("No function with the `#entry` attribute found", Diagnostic::Location::NONE);
			return evo::resultError;
		}

		if(this->expecting_panic && this->panic.has_value() == false){
			this->emitError("No function with the `#builtin(\"panic\")` attribute found", Diagnostic::Location::NONE);
			return evo::resultError;
		}


		evo::debugAssert(
			this->pir_module.getTarget() == core::Target::getNative()
				|| this->pir_module.getTarget() == core::Target(
					core::Target::Architecture::getNative(), core::Target::Platform::PANTHER_VM
				),
			"Can only run entry if target is native or Panther"
		);


		auto pir_timer = this->timers.lower_to_pir_runtime.start();

		auto sema_to_pir = SemaToPIR(*this, this->pir_module, this->sema_to_pir_data);
		sema_to_pir.lowerRuntime();

		pir_timer.stop();

		this->deinit_comptime_execution_engine_funcs();


		// Uncomment this for debug printing
		// {
		// 	auto llvm_context = llvmint::LLVMContext();
		// 	llvm_context.init();
		// 	EVO_DEFER([&](){ llvm_context.deinit(); });

		// 	evo::println(
		// 		pir::lowerToLLVMIR(
		// 			this->pir_module,
		// 			pir::OptMode::NONE,
		// 			true,
		// 			llvm_context.native(),
		// 			{}
		// 		)
		// 	);
		// }


		switch(exec_mode){
			case ExecutionMode::INTERPRETER: {
				if(source_manager.getCFamilySourceIDRange().empty() == false){
					this->emitError(
						"Executing the interpreter with C-family modules is currenlty unsupported",
						Diagnostic::Location::NONE
					);
					return evo::resultError;
				}

				auto panther_vm_context = PantherVMContext();
				panther_vm_context_lookup.push_main_thread_context(&panther_vm_context);

				EVO_DEFER([&](){
					panther_vm_context.clear_current_allocations([&](void* ptr, size_t size) -> void {
						core::memPageDealloc(ptr, size);
					});

					panther_vm_context_lookup.pop_main_thread_context();
				});

				this->init_panther_vm_execution_engine_funcs();


				const pir::Function::ID entry_func_pir_id = this->sema_to_pir_data.lookupFunction(
					*this->entry.load(std::memory_order::relaxed)
				);

				auto execution_timer = this->timers.execution.start();

				evo::Expected<core::GenericValue, pir::ExecutionEngine::FuncRunError> run_result = 
					this->execution_engine.runFunction(entry_func_pir_id, std::span<core::GenericValue>());

				execution_timer.stop();

				if(run_result.has_value() == false){
					this->interpreter_result_emit_diagnostic(run_result.error());
					return evo::resultError;
				}

				return static_cast<uint8_t>(run_result.value().getInt(8));
			} break;


			case ExecutionMode::JIT: {
				const pir::Function::ID pir_entry =
					sema_to_pir.createJITEntry(*this->entry.load(std::memory_order::relaxed));

				///////////////////////////////////
				// setup jit engine

				auto jit_engine = pir::JITEngine();
				jit_engine.init(pir::JITEngine::InitConfig{
					.allowDefaultSymbolLinking = allow_default_symbol_linking,
				});
				EVO_DEFER([&](){ jit_engine.deinit(); });


				{
					const evo::Expected<void, evo::SmallVector<std::string>> add_module_result =
						jit_engine.addModule(this->pir_module);
					if(add_module_result.has_value() == false){
						this->jit_engine_result_emit_diagnostic(add_module_result.error());
						return evo::resultError;
					}
				}


				///////////////////////////////////
				// clang 

				auto clang_modules = evo::SmallVector<std::pair<llvmint::LLVMContext, llvm::Module*>>();
				clang_modules.reserve(source_manager.getCFamilySourceIDRange().size());

				auto diagnostic_list = clangint::DiagnosticList();

				for(CFamilySource::ID c_family_source_id : source_manager.getCFamilySourceIDRange()){
					const CFamilySource& c_family_source = source_manager[c_family_source_id];

					if(c_family_source.isImportedByPthr() == false){ continue; }

					auto llvm_context = llvmint::LLVMContext();
					llvm_context.init();


					const evo::Result<llvm::Module*> clang_module = get_clang_module(
						c_family_source,
						llvm_context,
						diagnostic_list,
						this->_config.target,
						this->_config.includeDebugInfo,
						*this,
						this->source_manager
					);

					if(clang_module.isError()){ return evo::resultError; }

					clang_modules.emplace_back(std::move(llvm_context), clang_module.value());
				}


				for(auto& pair : clang_modules){
					const evo::Expected<void, evo::SmallVector<std::string>> add_module_result =
						jit_engine.addModule(pair.first.steal(), pair.second);

					if(add_module_result.has_value() == false){
						this->jit_engine_result_emit_diagnostic(add_module_result.error());
						return evo::resultError;
					}
				}



				///////////////////////////////////
				// run

				auto execution_timer = this->timers.execution.start();
				EVO_DEFER([&](){ execution_timer.stop(); });

				return jit_engine.getSymbol<uint8_t(*)(void)>("PTHR.entry")();
			} break;
		}

		evo::unreachable();
	}



	auto Context::runBuildSystem(
		const CreatePantherBuildCallback& create_panther_build_callback,
		ExecutionMode exec_mode,
		bool allow_default_symbol_linking
	) -> evo::Result<uint8_t> {
		evo::debugAssert(this->_config.compilerMode == Config::CompilerMode::BUILD, "Must be in build system mode");

		if(this->entry.load(std::memory_order::relaxed).has_value() == false){
			this->emitError("No function with the [#entry] attribute found", Diagnostic::Location::NONE);
			return evo::resultError;
		}


		evo::debugAssert(
			this->pir_module.getTarget() == core::Target::getNative()
				|| this->pir_module.getTarget() == core::Target(
					core::Target::Architecture::getNative(), core::Target::Platform::PANTHER_VM
				),
			"Can only run entry if target is native or Panther"
		);

		auto pir_timer = this->timers.lower_to_pir_runtime.start();

		sema_to_pir_data.createJITBuildFuncDecls(this->pir_module);

		auto sema_to_pir = SemaToPIR(*this, this->pir_module, this->sema_to_pir_data);
		sema_to_pir.lowerRuntime();
		const pir::Function::ID pir_entry = sema_to_pir.createJITEntry(*this->entry.load(std::memory_order::relaxed));

		pir_timer.stop();


		this->_create_panther_build_callback = &create_panther_build_callback;

		switch(exec_mode){
			case ExecutionMode::INTERPRETER: {
				this->deinit_comptime_execution_engine_funcs();

				auto panther_vm_context = PantherVMContext();
				panther_vm_context_lookup.push_main_thread_context(&panther_vm_context);
				EVO_DEFER([&](){
					panther_vm_context.clear_current_allocations([&](void* ptr, size_t size) -> void {
						core::memPageDealloc(ptr, size);
					});

					panther_vm_context_lookup.pop_main_thread_context();
				});

				this->init_panther_vm_execution_engine_funcs();

				this->execution_engine.registerExternFunc(
					this->sema_to_pir_data.getJITBuildFuncs().create_panther_build,
					[](Context* context, PantherBuildConfig* config) -> bool {
						return context->_create_panther_build_callback->operator()(*config).isSuccess();
					}
				);


				static constexpr pir::ExecutionEngine::FuncRunError::Code UNKNOWN_EXCEPTION_IN_EXTERN_FUNC = 
					pir::ExecutionEngine::FuncRunError::Code::UNKNOWN_EXCEPTION_IN_EXTERN_FUNC;

				if(this->_config.useInterpreterDebugger){
					this->execution_engine.setDebugger(
						[&](pir::ExecutionEngineDebuggerInterface& debugger, const pir::Module& module)
						-> evo::Expected<core::GenericValue, pir::ExecutionEngineExecutor::FuncRunError::Code> {
							if(
								debugger.getLastErrorCode().has_value()
								&& *debugger.getLastErrorCode() == UNKNOWN_EXCEPTION_IN_EXTERN_FUNC
							){
								return evo::Unexpected<pir::ExecutionEngineExecutor::FuncRunError::Code>(
									UNKNOWN_EXCEPTION_IN_EXTERN_FUNC
								);

							}else{
								const auto lock = std::scoped_lock(this->diagnostic_callback_mutex);
								return pir::getDefaultDebugger()(debugger, module);
							}
						}
					);
				}


				const pir::Function::ID entry_func_pir_id = this->sema_to_pir_data.lookupFunction(
					*this->entry.load(std::memory_order::relaxed)
				);

				evo::Expected<core::GenericValue, pir::ExecutionEngine::FuncRunError> run_result = 
					this->execution_engine.runFunction(entry_func_pir_id, std::span<core::GenericValue>());

				if(run_result.has_value() == false){
					this->interpreter_result_emit_diagnostic(run_result.error());
					return evo::resultError;
				}

				return static_cast<uint8_t>(run_result.value().getInt(8));
			} break;

			case ExecutionMode::JIT: {
				this->execution_engine.deinit();

				auto jit_engine = pir::JITEngine();
				jit_engine.init(pir::JITEngine::InitConfig{
					.allowDefaultSymbolLinking = allow_default_symbol_linking,
				});
				EVO_DEFER([&](){ jit_engine.deinit(); });


				const evo::Expected<void, evo::SmallVector<std::string>> register_result = 
					jit_engine.registerFuncs({
						pir::JITEngine::FuncRegisterInfo(
							"PTHR.BUILD.createPantherBuild",
							[](Context* context, PantherBuildConfig* config) -> bool {
								return context->_create_panther_build_callback->operator()(*config).isSuccess();
							}
						),
					});

				if(register_result.has_value() == false){
					this->jit_engine_result_emit_diagnostic(register_result.error());
					return evo::resultError;
				}

				const evo::Expected<void, evo::SmallVector<std::string>> add_module_result =
					jit_engine.addModule(this->pir_module);
				if(add_module_result.has_value() == false){
					this->jit_engine_result_emit_diagnostic(add_module_result.error());
					return evo::resultError;
				}

				return jit_engine.getSymbol<uint8_t(*)(void)>("PTHR.entry")();
			} break;
		}

		evo::unreachable();
	}






	static auto get_clang_modules(
		llvmint::LLVMContext& llvm_context,
		SourceManager& source_manager,
		core::Target target,
		bool include_debug_info,
		Context& context
	) -> evo::Result<evo::SmallVector<llvm::Module*>> {
		auto clang_modules = evo::SmallVector<llvm::Module*>();
		clang_modules.reserve(source_manager.getCFamilySourceIDRange().size());

		auto diagnostic_list = clangint::DiagnosticList();

		for(CFamilySource::ID c_family_source_id : source_manager.getCFamilySourceIDRange()){
			const CFamilySource& c_family_source = source_manager[c_family_source_id];

			if(c_family_source.isImportedByPthr() == false){ continue; }

			const evo::Result<llvm::Module*> clang_module = get_clang_module(
				c_family_source, llvm_context, diagnostic_list, target, include_debug_info, context, source_manager
			);

			if(clang_module.isError()){ return evo::resultError; }

			clang_modules.emplace_back(clang_module.value());
		}

		return clang_modules;
	}


	auto Context::lowerToLLVMIR() -> evo::Result<std::string> {
		auto llvmir_timer = this->timers.lower_to_llvmir.start();
		EVO_DEFER([&](){ llvmir_timer.stop(); });

		auto llvm_context = llvmint::LLVMContext();
		llvm_context.init();
		EVO_DEFER([&](){ llvm_context.deinit(); });

		evo::Result<evo::SmallVector<llvm::Module*>> clang_modules = get_clang_modules(
			llvm_context, this->source_manager, this->_config.target, this->_config.includeDebugInfo, *this
		);

		if(clang_modules.isError()){ return evo::resultError; }

		return pir::lowerToLLVMIR(
			this->pir_module,
			this->_config.optMode,
			true,
			llvm_context.native(),
			std::move(clang_modules.value()),
			&this->timers.lower_to_llvmir,
			&this->timers.llvmir_optimize,
			&this->timers.link
		);
	}

	auto Context::lowerToAssembly() -> evo::Result<std::string> {
		auto llvm_context = llvmint::LLVMContext();
		llvm_context.init();
		EVO_DEFER([&](){ llvm_context.deinit(); });

		evo::Result<evo::SmallVector<llvm::Module*>> clang_modules = get_clang_modules(
			llvm_context, this->source_manager, this->_config.target, this->_config.includeDebugInfo, *this
		);

		if(clang_modules.isError()){ return evo::resultError; }

		return pir::lowerToAssembly(
			this->pir_module,
			this->_config.optMode,
			true,
			llvm_context.native(),
			std::move(clang_modules.value()),
			&this->timers.lower_to_llvmir,
			&this->timers.llvmir_optimize,
			&this->timers.link,
			&this->timers.lower_to_object_or_assembly
		);
	}

	auto Context::lowerToObject() -> evo::Result<std::vector<evo::byte>> {
		auto llvm_context = llvmint::LLVMContext();
		llvm_context.init();
		EVO_DEFER([&](){ llvm_context.deinit(); });

		evo::Result<evo::SmallVector<llvm::Module*>> clang_modules = get_clang_modules(
			llvm_context, this->source_manager, this->_config.target, this->_config.includeDebugInfo, *this
		);

		if(clang_modules.isError()){ return evo::resultError; }

		return pir::lowerToObject(
			this->pir_module,
			this->_config.optMode,
			true,
			llvm_context.native(),
			std::move(clang_modules.value()),
			&this->timers.lower_to_llvmir,
			&this->timers.llvmir_optimize,
			&this->timers.link,
			&this->timers.lower_to_object_or_assembly
		);
	}





	//////////////////////////////////////////////////////////////////////
	// adding sources

	auto Context::addSourceFile(const fs::path& path, Source::Package::ID package_id) -> AddSourceResult {
		evo::debugAssert(this->mayAddSourceFile(), "Cannot add any source files");
		
		const Source::Package& package = this->source_manager.getPackage(package_id);
		const fs::path target_path = create_absolute_path(path, package.basePath);

		if(path_exitsts(target_path) == false){ return AddSourceResult::DOESNT_EXIST; }
		if(std::filesystem::is_directory(target_path)){ return AddSourceResult::NOT_FILE; }

		this->files_to_load.emplace_back(target_path, package_id);

		return AddSourceResult::SUCCESS;
	}

	auto Context::addSourceDirectory(const fs::path& directory, Source::Package::ID package_id) -> AddSourceResult {
		evo::debugAssert(this->mayAddSourceFile(), "Cannot add any source files");

		const Source::Package& package = this->source_manager.getPackage(package_id);
		const fs::path target_directory = create_absolute_path(directory, package.basePath);

		if(path_exitsts(target_directory) == false){ return AddSourceResult::DOESNT_EXIST; }
		if(std::filesystem::is_directory(target_directory) == false){ return AddSourceResult::NOT_DIRECTORY; }

		for(const fs::path& file_path : std::filesystem::directory_iterator(target_directory)){
			if(path_is_pthr_file(file_path)){
				this->files_to_load.emplace_back(create_absolute_path(file_path, package.basePath), package_id);
			}
		}

		return AddSourceResult::SUCCESS;
	}

	auto Context::addSourceDirectoryRecursive(const fs::path& directory, Source::Package::ID package_id)
	-> AddSourceResult {
		evo::debugAssert(this->mayAddSourceFile(), "Cannot add any source files");

		const Source::Package& package = this->source_manager.getPackage(package_id);
		const fs::path target_directory = create_absolute_path(directory, package.basePath);

		if(path_exitsts(target_directory) == false){ return AddSourceResult::DOESNT_EXIST; }
		if(std::filesystem::is_directory(target_directory) == false){ return AddSourceResult::NOT_DIRECTORY; }

		for(const fs::path& file_path : std::filesystem::recursive_directory_iterator(target_directory)){
			if(path_is_pthr_file(file_path)){
				this->files_to_load.emplace_back(create_absolute_path(file_path, package.basePath), package_id);
			}
		}

		return AddSourceResult::SUCCESS;
	}

	auto Context::addStdLib(Source::Package::ID package_id) -> void {
		evo::debugAssert(this->mayAddSourceFile(), "Cannot add any source files");
		evo::debugAssert(this->added_std_lib == false, "already added std lib");

		const Source::Package& package = this->source_manager.getPackage(package_id);
		const fs::path normalized_path = package.basePath.lexically_normal();

		for(const fs::path& file_path : std::filesystem::recursive_directory_iterator(normalized_path)){
			if(path_is_pthr_file(file_path)){
				if(file_path.stem() == "std"){ this->source_manager.add_special_name_path("std", file_path); }
			}
		}

		this->added_std_lib = true;
	}


	auto Context::stdLibWasAdded() const -> bool {
		return this->added_std_lib;
	}



	auto Context::addCHeaderFile(
		const fs::path& path,
		evo::SmallVector<std::string>&& system_include_directories,
		evo::SmallVector<std::string>&& include_directories,
		bool add_includes_to_pub_api
	) -> AddSourceResult {
		evo::debugAssert(this->mayAddSourceFile(), "Cannot add any source files");

		const fs::path normalized_path = create_absolute_path(path, std::filesystem::current_path());

		if(path_exitsts(normalized_path) == false){ return AddSourceResult::DOESNT_EXIST; }
		if(std::filesystem::is_directory(normalized_path)){ return AddSourceResult::NOT_FILE; }


		this->c_headers_to_load.emplace_back(
			normalized_path,
			std::move(system_include_directories),
			std::move(include_directories),
			add_includes_to_pub_api
		);
		return AddSourceResult::SUCCESS;
	}

	auto Context::addCPPHeaderFile(
		const fs::path& path,
		evo::SmallVector<std::string>&& system_include_directories,
		evo::SmallVector<std::string>&& include_directories,
		bool add_includes_to_pub_api
	) -> AddSourceResult {
		evo::debugAssert(this->mayAddSourceFile(), "Cannot add any source files");

		const fs::path normalized_path = create_absolute_path(path, std::filesystem::current_path());

		if(path_exitsts(normalized_path) == false){ return AddSourceResult::DOESNT_EXIST; }
		if(std::filesystem::is_directory(normalized_path)){ return AddSourceResult::NOT_FILE; }


		this->cpp_headers_to_load.emplace_back(
			normalized_path,
			std::move(system_include_directories),
			std::move(include_directories),
			add_includes_to_pub_api
		);
		return AddSourceResult::SUCCESS;
	}



	//////////////////////////////////////////////////////////////////////
	// task 

	[[nodiscard]] auto Context::load_source(
		fs::path&& path, Source::Package::ID package_id
	) -> evo::Result<Source::ID> {
		if(std::filesystem::exists(path) == false){
			this->emitError(std::format("File \"{}\" does not exist", path.string()), Diagnostic::Location::NONE);
			return evo::resultError;
		}

		evo::Result<std::string> file_data = evo::fs::readFile(path.string());
		if(file_data.isError()){
			this->emitError(std::format("Failed to load file: \"{}\"", path.string()), Diagnostic::Location::NONE);
			return evo::resultError;
		}

		return this->source_manager.create_source(std::move(path), std::move(file_data.value()), package_id);
	}


	auto Context::tokenize_impl(fs::path&& path, Source::Package::ID package_id)
	-> void {
		const evo::Result<Source::ID> new_source = this->load_source(std::move(path), package_id);
		if(new_source.isError()){ return; }

		if(panther::tokenize(*this, new_source.value()).isError()){ return; }
	}


	auto Context::parse_impl(fs::path&& path, Source::Package::ID package_id)
	-> void {
		const evo::Result<Source::ID> new_source = this->load_source(std::move(path), package_id);
		if(new_source.isError()){ return; }

		if(panther::tokenize(*this, new_source.value()).isError()){ return; }
		if(panther::parse(*this, new_source.value()).isError()){ return; }
	}

	auto Context::build_symbol_procs_impl(
		fs::path&& path, Source::Package::ID package_id
	) -> evo::Result<Source::ID> {
		const evo::Result<Source::ID> new_source = this->load_source(std::move(path), package_id);
		if(new_source.isError()){ return evo::resultError; }

		if(panther::tokenize(*this, new_source.value()).isError()){ return evo::resultError; }
		if(panther::parse(*this, new_source.value()).isError()){ return evo::resultError; }
		if(panther::build_symbol_procs(*this, new_source.value()).isError()){ return evo::resultError; }

		return new_source.value();
	}



	auto Context::analyze_c_family_header_impl(
		std::filesystem::path&& path,
		evo::SmallVector<std::string>&& system_include_directories,
		evo::SmallVector<std::string>&& include_directories,
		bool add_includes_to_pub_api,
		bool is_cpp
	) -> void {
		const std::string filepath_str = path.string();

		const evo::Result<std::string> file = evo::fs::readFile(filepath_str);
		if(file.isError()){
			this->emitError(std::format("Failed to load file: \"{}\"", filepath_str), Diagnostic::Location::NONE);
			return;
		}


		CFamilySource::ID created_c_family_source_id = [&]() -> CFamilySource::ID {
			if(this->_config.includeDebugInfo){
				return this->source_manager.create_c_family_source_with_debug_info(
					std::filesystem::path(filepath_str),
					evo::copy(system_include_directories),
					evo::copy(include_directories),
					evo::copy(file.value()),
					is_cpp,
					this->pir_module
				);

			}else{
				return this->source_manager.create_c_family_source(
					std::filesystem::path(filepath_str),
					evo::copy(system_include_directories),
					evo::copy(include_directories),
					evo::copy(file.value()),
					is_cpp
				);
			}
		}();



		auto diagnostic_list = pcit::clangint::DiagnosticList();

		const auto opts = [&]() -> evo::Variant<clangint::COpts, clangint::CPPOpts> {
			if(is_cpp){
				return clangint::CPPOpts();
			}else{
				return clangint::COpts();
			}
		}();

		auto clang_api = pcit::clangint::API();
		const evo::Result<> get_clang_header_api_res = pcit::clangint::getHeaderAPI(
			filepath_str,
			std::string_view(file.value()),
			opts,
			this->getConfig().target,
			this->getConfig().includeDebugInfo,
			diagnostic_list,
			system_include_directories,
			include_directories,
			clang_api
		);


		const bool errored =
			analyze_and_print_clang_diagnostics(diagnostic_list, *this, this->source_manager, is_cpp, true).isError();

		if(get_clang_header_api_res.isError() || errored){ return; }


		CFamilySource& created_c_family_source = this->source_manager[created_c_family_source_id];


		auto type_map = std::unordered_map<std::string, BaseType::ID>();

		for(size_t i = 0; const clangint::API::Decl& decl : clang_api.getDecls()){
			EVO_DEFER([&](){ i += 1; });

			decl.visit([&](const auto& decl_ptr) -> void {
				using DeclPtr = std::decay_t<decltype(decl_ptr)>;
				
				pir::Module* debug_pir_module = nullptr;
				if(this->getConfig().includeDebugInfo){
					debug_pir_module = &this->pir_module;
				}

				const CFamilySource::ID source_c_family_source_id = this->source_manager.getOrCreateCFamilySourceID(
					evo::copy(decl_ptr->declFilePath), is_cpp, debug_pir_module
				).id;

				CFamilySource& source_c_family_source = this->source_manager[source_c_family_source_id];

				if constexpr(std::is_same<DeclPtr, clangint::API::Alias*>()){
					const clangint::API::Alias& alias_decl = *decl_ptr;

					const std::optional<TypeInfo::VoidableID> panther_type = 
						clang_type_to_panther_type(alias_decl.type, this->type_manager, type_map);

					if(panther_type.has_value() == false){ return; }

					if(panther_type->isVoid()){ return; }


					const CFamilySource::Symbol created_symbol = source_c_family_source.getOrCreateSourceSymbol(
						alias_decl.name,
						[&]() -> CFamilySource::Symbol {
							return this->type_manager.createAlias(
								BaseType::Alias(
									source_c_family_source_id,
									source_c_family_source.createDeclInfo(
										alias_decl.name, alias_decl.declLine, alias_decl.declCollumn
									),
									std::nullopt,
									panther_type->asTypeID(),
									false
								)
							);
						}
					);

					type_map.emplace(alias_decl.name, created_symbol.as<BaseType::ID>());

					if(source_c_family_source_id == created_c_family_source_id){
						created_c_family_source.addImportedSymbol(
							alias_decl.name, created_symbol, source_c_family_source_id, add_includes_to_pub_api
						);
					}

				}else if constexpr(std::is_same<DeclPtr, clangint::API::Struct*>()){
					const clangint::API::Struct& struct_decl = *decl_ptr;

					auto member_vars = evo::SmallVector<BaseType::Struct::MemberVar>();
					member_vars.reserve(struct_decl.members.size());
					for(const clangint::API::Struct::Member& member_var : struct_decl.members){
						const std::optional<TypeInfo::VoidableID> panther_type = 
							clang_type_to_panther_type(member_var.type, this->type_manager, type_map);

						if(panther_type.has_value() == false){ return; }

						member_vars.emplace_back(
							AST::VarDef::Kind::VAR,
							source_c_family_source.createDeclInfo(
								member_var.name, member_var.declLine, member_var.declCollumn
							),
							panther_type->asTypeID(),
							std::nullopt
						);
					}

					auto member_vars_abi = evo::SmallVector<BaseType::Struct::MemberVar*>();
					member_vars_abi.reserve(member_vars.size());
					for(BaseType::Struct::MemberVar& value : member_vars){
						member_vars_abi.emplace_back(&value);
					}

					const CFamilySource::Symbol created_symbol = source_c_family_source.getOrCreateSourceSymbol(
						struct_decl.name,
						[&]() -> CFamilySource::Symbol {
							const BaseType::ID created_struct_id = this->type_manager.createStruct(
								BaseType::Struct{
									.sourceID          =  source_c_family_source_id,
									.name              =  source_c_family_source.createDeclInfo(
										struct_decl.name, struct_decl.declLine, struct_decl.declCollumn
									),
									.parent            =  std::nullopt,
									.templateID        =  std::nullopt,
									.instantiation     =  std::numeric_limits<uint32_t>::max(),
									.memberVars        =  std::move(member_vars),
									.memberVarsABI     =  std::move(member_vars_abi),
									.namespacedMembers =  nullptr,
									.scopeLevel        =  nullptr,
									.isPrivate         =  true,
									.isOrdered         =  false,
									.isPacked          =  false,
								}
							);

							return CFamilySource::Symbol(std::in_place_type<BaseType::ID>, created_struct_id);
						}
					);

					type_map.emplace(struct_decl.name, created_symbol.as<BaseType::ID>());

					if(source_c_family_source_id == created_c_family_source_id){
						created_c_family_source.addImportedSymbol(
							struct_decl.name, created_symbol, source_c_family_source_id, add_includes_to_pub_api
						);
					}

				}else if constexpr(std::is_same<DeclPtr, clangint::API::Union*>()){
					const clangint::API::Union& union_decl = *decl_ptr;

					auto fields = evo::SmallVector<BaseType::Union::Field>();
					fields.reserve(union_decl.fields.size());
					for(const clangint::API::Union::Field& field : union_decl.fields){
						const std::optional<TypeInfo::VoidableID> panther_type = 
							clang_type_to_panther_type(field.type, this->type_manager, type_map);
						if(panther_type.has_value() == false){ return; }

						fields.emplace_back(
							source_c_family_source.createDeclInfo(field.name, field.declLine, field.declCollumn),
							panther_type->asTypeID()
						);
					}

					const CFamilySource::Symbol created_symbol = source_c_family_source.getOrCreateSourceSymbol(
						union_decl.name,
						[&]() -> CFamilySource::Symbol {
							return this->type_manager.createUnion(
								BaseType::Union{
									.sourceID          = source_c_family_source_id,
									.name              = source_c_family_source.createDeclInfo(
										union_decl.name, union_decl.declLine, union_decl.declCollumn
									),
									.parent            = std::nullopt,
									.fields            = std::move(fields),
									.namespacedMembers = nullptr,
									.scopeLevel        = nullptr,
									.isPrivate         = false,
									.isUntagged        = true,
									.isManualLifetime  = false,
									.defCompleted      = true,
								}
							);
						}
					);

					type_map.emplace(union_decl.name, created_symbol.as<BaseType::ID>());

					if(source_c_family_source_id == created_c_family_source_id){
						created_c_family_source.addImportedSymbol(
							union_decl.name, created_symbol, source_c_family_source_id, add_includes_to_pub_api
						);
					}

				}else if constexpr(std::is_same<DeclPtr, clangint::API::Enum*>()){
					const clangint::API::Enum& enum_decl = *decl_ptr;

					const std::optional<TypeInfo::VoidableID> panther_type = 
						clang_type_to_panther_type(enum_decl.type, this->type_manager, type_map);
					if(panther_type.has_value() == false){ return; }

					const BaseType::ID panther_base_type_id = 
						this->type_manager.getTypeInfo(panther_type->asTypeID()).baseTypeID();

					const size_t bit_width = this->type_manager.numBits(panther_base_type_id, false);
					const bool is_signed = this->type_manager.isSignedIntegral(panther_base_type_id);

					auto enumerators = evo::SmallVector<BaseType::Enum::Enumerator>();
					enumerators.reserve(enum_decl.enumerators.size());
					for(const clangint::API::Enum::Enumerator& enumerator : enum_decl.enumerators){
						enumerators.emplace_back(
							source_c_family_source.createDeclInfo(
								enumerator.name, enumerator.declLine, enumerator.declCollumn
							),
							core::GenericInt(unsigned(bit_width), std::bit_cast<uint64_t>(enumerator.value), is_signed)
						);
					}

					const CFamilySource::Symbol created_symbol = source_c_family_source.getOrCreateSourceSymbol(
						enum_decl.name,
						[&]() -> CFamilySource::Symbol {
							return this->type_manager.createEnum(
								BaseType::Enum{
									.sourceID          = source_c_family_source_id,
									.name              = source_c_family_source.createDeclInfo(
										enum_decl.name, enum_decl.declLine, enum_decl.declCollumn
									),
									.parent            = std::nullopt,
									.enumerators       = std::move(enumerators),
									.underlyingTypeID  = panther_base_type_id.primitiveID(),
									.namespacedMembers = nullptr,
									.scopeLevel        = nullptr,
									.isPrivate         = false,
									.defCompleted      = true,
								}
							);
						}
					);

					type_map.emplace(enum_decl.name, created_symbol.as<BaseType::ID>());

					if(source_c_family_source_id == created_c_family_source_id){
						created_c_family_source.addImportedSymbol(
							enum_decl.name, created_symbol, source_c_family_source_id, add_includes_to_pub_api
						);
					}

				}else if constexpr(std::is_same<DeclPtr, clangint::API::Function*>()){
					const clangint::API::Function& function_decl = *decl_ptr;

					const clangint::Type func_type =
						clangint::Type(function_decl.type, evo::SmallVector<clangint::Type::Qualifier>(), true);

					const std::optional<TypeInfo::VoidableID> panther_func_type = 
						clang_type_to_panther_type(func_type, this->type_manager, type_map);
					if(panther_func_type.has_value() == false){ return; }


					const CFamilySource::Symbol created_symbol = source_c_family_source.getOrCreateSourceSymbol(
						function_decl.name,
						[&]() -> CFamilySource::Symbol {
							auto params = evo::SmallVector<sema::Func::Param>();
							params.reserve(function_decl.params.size());
							for(const clangint::API::Function::Param& param : function_decl.params){
								params.emplace_back(
									source_c_family_source.createDeclInfo(
										param.name, param.declLine, param.declCollumn
									),
									std::nullopt,
									false
								);
							}

							return this->sema_buffer.createFunc(
								source_c_family_source_id,
								source_c_family_source.createDeclInfo(
									function_decl.name, function_decl.declLine, function_decl.declCollumn
								),
								evo::copy(function_decl.mangled_name),
								std::nullopt,
								this->type_manager.getTypeInfo(panther_func_type->asTypeID()).baseTypeID().funcID(),
								std::move(params),
								evo::SmallVector<Token::ID>(),
								evo::SmallVector<Token::ID>(),
								std::nullopt,
								uint32_t(function_decl.params.size()),
								false,
								sema::Func::Attributes{
									.isPrivate  = false,
									.isRTDiff   = false,
									.isExport   = true,
									.isImplicit = false,
									.isNaked    = false,
								}
							);
						}
					);

					if(source_c_family_source_id == created_c_family_source_id){
						created_c_family_source.addImportedSymbol(
							function_decl.name, created_symbol, source_c_family_source_id, add_includes_to_pub_api
						);

						if(function_decl.isInlined){
							created_c_family_source.addInlinedFuncName(function_decl.name);
						}
					}


				}else if constexpr(std::is_same<DeclPtr, clangint::API::GlobalVar*>()){
					const clangint::API::GlobalVar& global_var_decl = *decl_ptr;

					const std::optional<TypeInfo::VoidableID> panther_var_type = 
						clang_type_to_panther_type(global_var_decl.type, this->type_manager, type_map);
					if(panther_var_type.has_value() == false){ return; }

					if(panther_var_type->isVoid()){ return; }


					const CFamilySource::Symbol created_symbol = source_c_family_source.getOrCreateSourceSymbol(
						global_var_decl.name,
						[&]() -> CFamilySource::Symbol {
							return this->sema_buffer.createGlobalVar(
								global_var_decl.isConst ? AST::VarDef::Kind::CONST : AST::VarDef::Kind::VAR,
								source_c_family_source_id,
								source_c_family_source.createDeclInfo(
									global_var_decl.name, global_var_decl.declLine, global_var_decl.declCollumn
								),
								global_var_decl.mangled_name,
								std::nullopt,
								std::monostate(),
								panther_var_type->asTypeID(),
								false,
								false,
								std::nullopt,
								true
							);
						}
					);

					if(source_c_family_source_id == created_c_family_source_id){
						created_c_family_source.addImportedSymbol(
							global_var_decl.name, created_symbol, source_c_family_source_id, add_includes_to_pub_api
						);
					}

				}else{
					static_assert(false, "Unsupported decl type");
				}
			});
		}


		for(const clangint::API::Macro& macro : clang_api.getMacros()){
			const auto decl_info_id = [&]() -> std::optional<CFamilySource::DeclInfoID> {
				if(macro.declFilePath.empty()){
					return std::nullopt;
				}else{
					return created_c_family_source.createDeclInfo(macro.name, macro.declLine, macro.declCollumn);
				}
			}();

			created_c_family_source.addDefine(macro.name, decl_info_id);

			switch(macro.value.kind()){
				case clangint::MacroExpr::Kind::NONE: {
					// do nothing, have no value or is not supported
				} break;

				case clangint::MacroExpr::Kind::BOOL: {
					created_c_family_source.addImportedSymbol(
						macro.name,
						this->sema_buffer.createGlobalVar(
							AST::VarDef::Kind::DEF,
							created_c_family_source_id,
							created_c_family_source.createDeclInfo(macro.name, macro.declLine, macro.declCollumn),
							macro.name,
							std::nullopt,
							sema::Expr(
								this->sema_buffer.createBoolValue(clang_api.macroExprBuffer.getBool(macro.value), false)
							),
							TypeManager::getTypeBool(),
							false,
							false,
							std::nullopt,
							true
						),
						created_c_family_source_id,
						true
					);
				} break;

				case clangint::MacroExpr::Kind::INTEGER: {
					const clangint::MacroExpr::Integer& int_value = clang_api.macroExprBuffer.getInteger(macro.value);

					const std::optional<TypeInfo::ID> int_type = [&]() -> std::optional<TypeInfo::ID> {
						if(int_value.type.has_value()){
							return clang_type_to_panther_type(*int_value.type, this->type_manager, type_map)
								.value().asTypeID();
						}else{
							return std::nullopt;
						}
					}();

					const sema::Expr expr_value = [&](){
						if(int_type.has_value()){
							return sema::Expr(
								this->sema_buffer.createIntValue(
									core::GenericInt::create<uint64_t>(int_value.value),
									this->type_manager.getTypeInfo(*int_type).baseTypeID()
								)
							);
						}else{
							return sema::Expr(
								this->sema_buffer.createIntValue(
									core::GenericInt::create<uint64_t>(int_value.value), std::nullopt
								)
							);
						}
					}();

					created_c_family_source.addImportedSymbol(
						macro.name,
						this->sema_buffer.createGlobalVar(
							AST::VarDef::Kind::DEF,
							created_c_family_source_id,
							created_c_family_source.createDeclInfo(macro.name, macro.declLine, macro.declCollumn),
							macro.name,
							std::nullopt,
							expr_value,
							int_type,
							false,
							false,
							std::nullopt,
							true
						),
						created_c_family_source_id,
						true
					);
				} break;

				case clangint::MacroExpr::Kind::FLOAT: {
					const clangint::MacroExpr::Float& float_value = clang_api.macroExprBuffer.getFloat(macro.value);

					const std::optional<TypeInfo::ID> float_type = [&]() -> std::optional<TypeInfo::ID> {
						if(float_value.type.has_value()){
							return clang_type_to_panther_type(*float_value.type, this->type_manager, type_map)
								.value().asTypeID();
						}else{
							return std::nullopt;
						}
					}();

					const sema::Expr expr_value = [&](){
						if(float_type.has_value()){
							return sema::Expr(
								this->sema_buffer.createFloatValue(
									core::GenericFloat::createF64(float_value.value),
									this->type_manager.getTypeInfo(*float_type).baseTypeID()
								)
							);
						}else{
							return sema::Expr(
								this->sema_buffer.createFloatValue(
									core::GenericFloat::createF64(float_value.value), std::nullopt
								)
							);
						}
					}();

					created_c_family_source.addImportedSymbol(
						macro.name,
						this->sema_buffer.createGlobalVar(
							AST::VarDef::Kind::DEF,
							created_c_family_source_id,
							created_c_family_source.createDeclInfo(
								macro.name, macro.declLine, macro.declCollumn
							),
							macro.name,
							std::nullopt,
							expr_value,
							float_type,
							false,
							false,
							std::nullopt,
							true
						),
						created_c_family_source_id,
						true
					);
				} break;

				case clangint::MacroExpr::Kind::IDENT: {
					const std::string& ident_value = clang_api.macroExprBuffer.getIdent(macro.value);

					const std::optional<CFamilySource::SymbolInfo> imported_symbol =
						created_c_family_source.getImportedSymbol(ident_value);

					if(imported_symbol.has_value()){
						created_c_family_source.addImportedSymbol(
							macro.name, imported_symbol.value().symbol, created_c_family_source_id, true
						);
					}
				} break;
			}
		}


		created_c_family_source.setSymbolImportComplete();
	}



	//////////////////////////////////////////////////////////////////////
	// misc


	auto Context::lookupSourceID(std::string_view lookup_path, const Source& calling_source)
	-> evo::Expected<Source::ID, LookupSourceIDError> {
		if(lookup_path.empty()){
			return evo::Unexpected(LookupSourceIDError::EMPTY_PATH);
		}

		const std::optional<Source::ID> special_name_lookup = 
			this->source_manager.lookupSpecialNameSourceID(lookup_path);

		if(special_name_lookup.has_value()){ return special_name_lookup.value(); }


		// generate path
		fs::path file_path = [&]() -> fs::path {
			fs::path relative_dir = calling_source.getPath();
			relative_dir.remove_filename();

			if(lookup_path.starts_with("./")){
				return relative_dir / fs::path(lookup_path.substr(2));

			}else if(lookup_path.starts_with(".\\")){
				return relative_dir / fs::path(lookup_path.substr(3));

			// }else if(lookup_path.starts_with("/") || lookup_path.starts_with("\\")){
			// 	return relative_dir / fs::path(lookup_path.substr(1));

			}else if(lookup_path.starts_with("../") || lookup_path.starts_with("..\\")){
				return relative_dir / fs::path(lookup_path);

			}else{
				const Source::Package& package = this->source_manager.getPackage(calling_source.getPackageID());
				return package.basePath / fs::path(lookup_path);
			}
		}().lexically_normal();


		if(calling_source.getPath() == file_path){
			return evo::Unexpected(LookupSourceIDError::SAME_AS_CALLER);
		}

		std::optional<Source::ID> lookup_source_id = this->source_manager.lookupSourceID(file_path.string());
		if(lookup_source_id.has_value()){ return lookup_source_id.value(); }

		const bool is_in_current_dynamic_file_load = [&](){
			const auto lock = std::scoped_lock(this->current_dynamic_file_load_lock);

			const bool contains = this->current_dynamic_file_load.contains(file_path);
			if(contains == false){ this->current_dynamic_file_load.emplace(file_path); }

			return contains;
		}();
			
		if(is_in_current_dynamic_file_load){
			while(lookup_source_id.has_value() == false){
				{
					const auto lock = std::scoped_lock(this->current_dynamic_file_load_failed_lock);
					const auto failed_find = this->current_dynamic_file_load_failed.find(file_path);

					if(failed_find != this->current_dynamic_file_load_failed.end()){
						return evo::Unexpected(failed_find->second);
					}
				}

				std::this_thread::yield();
				lookup_source_id = this->source_manager.lookupSourceID(file_path.string());
			}

			const Source& lookup_source = this->source_manager[lookup_source_id.value()];

			while(lookup_source.is_ready_for_sema == false){
				std::this_thread::yield();
			}

			return lookup_source_id.value();
		}



		if(evo::fs::exists(file_path.string()) == false){
			{
				const auto lock = std::scoped_lock(this->current_dynamic_file_load_failed_lock);
				this->current_dynamic_file_load_failed.emplace(file_path, LookupSourceIDError::DOESNT_EXIST);
			}

			return evo::Unexpected(LookupSourceIDError::DOESNT_EXIST);
		}


		if(this->_config.compilerMode == Config::CompilerMode::COMPILE){
			{
				const auto lock = std::scoped_lock(this->current_dynamic_file_load_failed_lock);
				this->current_dynamic_file_load_failed.emplace(file_path, LookupSourceIDError::NOT_ONE_OF_SOURCES);
			}

			return evo::Unexpected(LookupSourceIDError::NOT_ONE_OF_SOURCES);
		}

		const evo::Result<Source::ID> dep_analysis_res = this->build_symbol_procs_impl(
			std::move(file_path), calling_source.getPackageID()
		);

		{
			const auto lock = std::scoped_lock(this->current_dynamic_file_load_lock);
			this->current_dynamic_file_load.erase(file_path);
		}

		if(dep_analysis_res.isError()){
			{
				const auto lock = std::scoped_lock(this->current_dynamic_file_load_failed_lock);
				this->current_dynamic_file_load_failed.emplace(
					file_path, LookupSourceIDError::FAILED_DURING_ANALYSIS_OF_NEWLY_LOADED
				);
			}

			return evo::Unexpected(LookupSourceIDError::FAILED_DURING_ANALYSIS_OF_NEWLY_LOADED);
		}


		Source& source = this->source_manager[dep_analysis_res.value()];
		const Source::Package& source_package = this->source_manager.getPackage(source.getPackageID());

		source.sema_scope_id = this->sema_buffer.getScopeManager().createScope();
		this->sema_buffer.getScopeManager().getScope(*source.sema_scope_id)
			.pushLevel(this->sema_buffer.getScopeManager().createLevel(source_package.warn));

		if(this->_config.includeDebugInfo){
			source.pir_file_id = this->pir_module.createMetaFile(
				std::format("PTHR.file-{}", dep_analysis_res.value().get()),
				source.getPath().string(),
				pir::meta::Language::PANTHER,
				std::format("PCIT-CPP v{}", core::VERSION)
			);
		}

		this->work_manager.visit([&](auto& work_manager_inst) -> void {
			if constexpr(std::is_same<std::decay_t<decltype(work_manager_inst)>, std::monostate>()){
				evo::debugFatalBreak("Should never be importing module if no work manager is running");

			}else{
				for(const auto& global_symbol_proc : source.global_symbol_procs){
					const SymbolProc::ID symbol_proc_id = global_symbol_proc.second;
					SymbolProc& symbol_proc = this->symbol_proc_manager.getSymbolProc(symbol_proc_id);
					if(symbol_proc.isWaiting() == false){
						symbol_proc.setStatusInQueue();
						work_manager_inst.addTask(symbol_proc_id);
					}
				}
			}
		});

		source.is_ready_for_sema = true;

		return dep_analysis_res.value();
	}



	auto Context::lookupCFamilySourceID(std::string_view lookup_path, const Source& calling_source, bool is_cpp)
	-> evo::Expected<CFamilySource::ID, LookupSourceIDError> {
		if(lookup_path.empty()){
			return evo::Unexpected(LookupSourceIDError::EMPTY_PATH);
		}


		// generate path
		fs::path file_path = [&]() -> fs::path {
			fs::path relative_dir = calling_source.getPath();
			relative_dir.remove_filename();

			if(lookup_path.starts_with("./")){
				return relative_dir / fs::path(lookup_path.substr(2));

			}else if(lookup_path.starts_with(".\\")){
				return relative_dir / fs::path(lookup_path.substr(3));

			// }else if(lookup_path.starts_with("/") || lookup_path.starts_with("\\")){
			// 	return relative_dir / fs::path(lookup_path.substr(1));

			}else if(lookup_path.starts_with("../") || lookup_path.starts_with("..\\")){
				return relative_dir / fs::path(lookup_path);

			}else{
				const Source::Package& package = this->source_manager.getPackage(calling_source.getPackageID());
				return package.basePath / fs::path(lookup_path);
			}
		}().lexically_normal();


		if(calling_source.getPath() == file_path){
			return evo::Unexpected(LookupSourceIDError::SAME_AS_CALLER);
		}

		std::optional<CFamilySource::ID> lookup_source_id =
			this->source_manager.lookupCFamilySourceID(file_path.string());
		if(lookup_source_id.has_value()){
			if(is_cpp != this->source_manager[*lookup_source_id].isCPP()){
				return evo::Unexpected(LookupSourceIDError::WRONG_LANGUAGE);
			}
			return lookup_source_id.value();
		}

		const bool current_dynamic_file_load_contains = [&](){
			const auto lock = std::scoped_lock(this->current_dynamic_file_load_lock);
			return this->current_dynamic_file_load.contains(file_path);
		}();
			
		if(current_dynamic_file_load_contains){
			while(lookup_source_id.has_value() == false){
				std::this_thread::yield();
				lookup_source_id = this->source_manager.lookupCFamilySourceID(file_path.string());
			}

			const CFamilySource& lookup_source = this->source_manager[lookup_source_id.value()];

			while(lookup_source.isSymbolImportComplete() == false){
				std::this_thread::yield();
			}

			return lookup_source_id.value();
		}

		this->current_dynamic_file_load.emplace(file_path);

		if(evo::fs::exists(file_path.string())){
			if(this->_config.compilerMode == Config::CompilerMode::COMPILE){
				return evo::Unexpected(LookupSourceIDError::NOT_ONE_OF_SOURCES);
			}

			this->analyze_c_family_header_impl(
				std::move(file_path),
				evo::SmallVector<std::string>(),
				evo::SmallVector<std::string>(),
				true,
				is_cpp
			);
		}

		return evo::Unexpected(LookupSourceIDError::DOESNT_EXIST);
	}




	auto Context::emit_diagnostic_impl(const Diagnostic& diagnostic) -> void {
		const auto lock_guard = std::lock_guard(this->diagnostic_callback_mutex);

		this->_diagnostic_callback(*this, diagnostic);
	}



	auto Context::jit_engine_result_emit_diagnostic(const evo::SmallVector<std::string>& messages) -> void {
		auto infos = evo::SmallVector<Diagnostic::Info>();
		for(const std::string& error : messages){
			infos.emplace_back(std::format("Message from LLVM: \"{}\"", error));
		}

		this->emitFatal(
			Diagnostic::createFatalMessage("Error trying to register functions to PIR JITEngine"),
			Diagnostic::Location::NONE,
			std::move(infos)
		);
	}


	auto Context::interpreter_result_emit_diagnostic(pir::ExecutionEngine::FuncRunError func_run_error) -> void {
		auto infos = evo::SmallVector<Diagnostic::Info>();

		switch(func_run_error.code){
			case pir::ExecutionEngine::FuncRunError::Code::ABORT: {
				infos.emplace_back("Cause of error: abort");
			} break;

			case pir::ExecutionEngine::FuncRunError::Code::BREAKPOINT: {
				infos.emplace_back("Cause of error: breakpoint");
			} break;

			case pir::ExecutionEngine::FuncRunError::Code::UNREGISTERED_EXTERN_FUNC: {
				infos.emplace_back("Cause of error: unregistered external function");
			} break;

			case pir::ExecutionEngine::FuncRunError::Code::EXCEEDED_MAX_CALL_DEPTH: {
				infos.emplace_back(
					std::format("Cause of error: exceeded max call depth ({})", this->execution_engine.maxCallDepth())
				);
			} break;

			case pir::ExecutionEngine::FuncRunError::Code::OUT_OF_BOUNDS_ACCESS: {
				infos.emplace_back("Cause of error: out-of-bounds access");
			} break;

			case pir::ExecutionEngine::FuncRunError::Code::NULLPTR_ACCESS: {
				infos.emplace_back("Cause of error: null-pointer access");
			} break;

			case pir::ExecutionEngine::FuncRunError::Code::SEG_FAULT: {
				infos.emplace_back("Cause of error: segmentation fault");
			} break;

			case pir::ExecutionEngine::FuncRunError::Code::ARITHMETIC_WRAP: {
				infos.emplace_back("Cause of error: arithmetic wrap");
			} break;

			case pir::ExecutionEngine::FuncRunError::Code::FLOATING_POINT_EXCEPTION: {
				infos.emplace_back("Cause of error: floating-point exception");
			} break;

			case pir::ExecutionEngine::FuncRunError::Code::UNKNOWN_EXCEPTION_IN_EXTERN_FUNC: {
				infos.emplace_back("Cause of error: unknown exception in external function call");
			} break;

			case pir::ExecutionEngine::FuncRunError::Code::INVALID_FUNCTION_POINTER: {
				infos.emplace_back("Cause of error: attempted to call an invalid function pointer");
			} break;

			case pir::ExecutionEngine::FuncRunError::Code::UNREACHABLE: {
				infos.emplace_back("Cause of error: reached an unreachable");
			} break;

			case pir::ExecutionEngine::FuncRunError::Code::INVALID_CODE: {
				// handled later
			} break;

			case pir::ExecutionEngine::FuncRunError::Code::ASSEMBLY: {
				infos.emplace_back("Cause of error: inline assembly cannot be executed by interpreter");
			} break;
		}


		Diagnostic::Info& stack_trace_info = infos.emplace_back("Stack Trace:");
		for(
			size_t i = func_run_error.stackTrace.size() - 1;
			const pir::ExecutionEngine::FuncRunError::StackFrame& stack_frame
			: func_run_error.stackTrace | std::views::reverse
		){
			const pir::Function& pir_func = this->getPIRModule().getFunction(stack_frame.funcID);

			if(pir_func.getMetaID().has_value()){
				const pir::meta::Function& pir_meta_func = this->getPIRModule().getMetaFunction(*pir_func.getMetaID());

				if(stack_frame.sourceLocation.has_value()){
					stack_trace_info.subInfos.emplace_back(
						std::format(
							"({}) {} ({}, {})",
							i,
							pir_meta_func.unmangledName,
							stack_frame.sourceLocation->line,
							stack_frame.sourceLocation->collumn
						)
					);

				}else{
					stack_trace_info.subInfos.emplace_back(std::format("({}) {}", i, pir_meta_func.unmangledName));
				}

			}else{
				if(stack_frame.sourceLocation.has_value()){
					stack_trace_info.subInfos.emplace_back(
						std::format(
							"({}) {} ({}, {})",
							i,
							pir_func.getName(),
							stack_frame.sourceLocation->line,
							stack_frame.sourceLocation->collumn
						)
					);
					
				}else{
					stack_trace_info.subInfos.emplace_back(std::format("({}) {}", i, pir_func.getName()));
				}
			}


			i -= 1;
		}


		if(func_run_error.code != pir::ExecutionEngine::FuncRunError::Code::INVALID_CODE){
			this->emitError(
				"Error occured while running interpreter",
				Diagnostic::Location::NONE,
				std::move(infos)
			);
		}else{
			this->emitFatal(
				"Invalid code encountered while running interpreter",
				Diagnostic::Location::NONE,
				std::move(infos)
			);
		}
	}





	auto Context::init_builtin_modules() -> void {
		///////////////////////////////////
		// helper types

		const TypeInfo::ID anonymous_type_deducer_type_id = this->type_manager.getOrCreateTypeInfo(
			TypeInfo(
				this->type_manager.createTypeDeducer(
					BaseType::TypeDeducer(std::nullopt, std::nullopt)
				)
			)
		);


		///////////////////////////////////
		// builtin modules

		BuiltinModule& pthr_module = this->source_manager[BuiltinModule::ID::PTHR];
		const BuiltinModule::StringID pthr_module_this_string = pthr_module.createString("this");

		BuiltinModule& build_module = this->source_manager[BuiltinModule::ID::BUILD];


		const TypeInfo::ID optional_string_ref_type_id = this->type_manager.getOrCreateTypeInfo(
			this->type_manager.getTypeInfo(TypeManager::getTypeStringRef()).copyWithPushedQualifier(
				TypeInfo::Qualifier::createOptional()
			)
		);


		const BaseType::Struct::ID panther_build_executable_output = this->create_builtin_struct(
			BuiltinModule::ID::BUILD,
			"BuildExecutableOutput",
			evo::SmallVector<BaseType::Struct::MemberVar>{
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("path"),
					TypeManager::getTypeStringRef(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("objectPath"),
					TypeManager::getTypeStringRef(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("linkPaths"),
					this->type_manager.getOrCreateTypeInfo(
						TypeInfo(
							this->type_manager.getOrCreateArrayRef(
								BaseType::ArrayRef(
									TypeManager::getTypeStringRef(),
									evo::SmallVector<BaseType::ArrayRef::Dimension>{
										BaseType::ArrayRef::Dimension::ptr()
									},
									std::nullopt,
									false
								)
							)
						)
					),
					std::nullopt,
					false
				),
			}
		);


		const BaseType::Struct::ID panther_build_object_output = this->create_builtin_struct(
			BuiltinModule::ID::BUILD,
			"BuildObjectOutput",
			evo::SmallVector<BaseType::Struct::MemberVar>{
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("path"),
					TypeManager::getTypeStringRef(),
					std::nullopt,
					false
				),
			}
		);


		const BaseType::Struct::ID panther_build_assembly_output = this->create_builtin_struct(
			BuiltinModule::ID::BUILD,
			"BuildAssemblyOutput",
			evo::SmallVector<BaseType::Struct::MemberVar>{
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("path"),
					optional_string_ref_type_id,
					std::nullopt,
					false
				),
			}
		);

		const BaseType::Struct::ID panther_build_llvmir_output = this->create_builtin_struct(
			BuiltinModule::ID::BUILD,
			"BuildLLVMIROutput",
			evo::SmallVector<BaseType::Struct::MemberVar>{
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("path"),
					optional_string_ref_type_id,
					std::nullopt,
					false
				),
			}
		);

		const BaseType::Struct::ID panther_build_pir_output = this->create_builtin_struct(
			BuiltinModule::ID::BUILD,
			"BuildPIROutput",
			evo::SmallVector<BaseType::Struct::MemberVar>{
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("path"),
					optional_string_ref_type_id,
					std::nullopt,
					false
				),
			}
		);


		const BaseType::Struct::ID panther_build_ast_output = this->create_builtin_struct(
			BuiltinModule::ID::BUILD,
			"BuildASTOutput",
			evo::SmallVector<BaseType::Struct::MemberVar>{
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("path"),
					optional_string_ref_type_id,
					std::nullopt,
					false
				),
			}
		);

		const BaseType::Struct::ID panther_build_tokens_output = this->create_builtin_struct(
			BuiltinModule::ID::BUILD,
			"BuildTokensOutput",
			evo::SmallVector<BaseType::Struct::MemberVar>{
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("path"),
					optional_string_ref_type_id,
					std::nullopt,
					false
				),
			}
		);


		{
			const BaseType::ID config_build_output_type = this->type_manager.createUnion(
				BaseType::Union{
					.sourceID          = BuiltinModule::ID::BUILD,
					.name              = build_module.createString("PantherOutput"),
					.fields            = evo::SmallVector<BaseType::Union::Field>{
						BaseType::Union::Field(
							build_module.createString("tokens"),
							this->type_manager.getOrCreateTypeInfo(
								TypeInfo(BaseType::ID(panther_build_tokens_output))
							)
						),
						BaseType::Union::Field(
							build_module.createString("ast"),
							this->type_manager.getOrCreateTypeInfo(
								TypeInfo(BaseType::ID(panther_build_ast_output))
							)
						),
						BaseType::Union::Field(
							build_module.createString("semanticAnalysis"),
							TypeInfo::VoidableID::Void()
						),
						BaseType::Union::Field(
							build_module.createString("pir"),
							this->type_manager.getOrCreateTypeInfo(
								TypeInfo(BaseType::ID(panther_build_pir_output))
							)
						),
						BaseType::Union::Field(
							build_module.createString("llvmir"),
							this->type_manager.getOrCreateTypeInfo(
								TypeInfo(BaseType::ID(panther_build_llvmir_output))
							)
						),
						BaseType::Union::Field(
							build_module.createString("assembly"),
							this->type_manager.getOrCreateTypeInfo(
								TypeInfo(BaseType::ID(panther_build_assembly_output))
							)
						),
						BaseType::Union::Field(
							build_module.createString("object"),
							this->type_manager.getOrCreateTypeInfo(
								TypeInfo(BaseType::ID(panther_build_object_output))
							)
						),
						BaseType::Union::Field(
							build_module.createString("run"),
							TypeInfo::VoidableID::Void()
						),
						BaseType::Union::Field(
							build_module.createString("executable"),
							this->type_manager.getOrCreateTypeInfo(
								TypeInfo(BaseType::ID(panther_build_executable_output))
							)
						),
					},
					.namespacedMembers = nullptr,
					.scopeLevel        = nullptr,
					.isPrivate         = false,
					.isUntagged        = false,
					.isManualLifetime  = false,
					.defCompleted      = true,
				}
			);


			build_module.createSymbol("BuildOutput", config_build_output_type);

			std::ignore = this->type_manager.getUnion(config_build_output_type.unionID());
		}



		const BaseType::Struct::ID package_warning_settings = this->create_builtin_struct(
			BuiltinModule::ID::BUILD,
			"PackageWarningSettings",
			evo::SmallVector<BaseType::Struct::MemberVar>{
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("methodCallOnNonMethod"),
					TypeManager::getTypeBool(),
					BaseType::Struct::MemberVar::DefaultValue(
						sema::Expr(this->sema_buffer.createBoolValue(true, false)), true
					),
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("memberTypeByValueAccessor"),
					TypeManager::getTypeBool(),
					BaseType::Struct::MemberVar::DefaultValue(
						sema::Expr(this->sema_buffer.createBoolValue(true, false)), true
					),
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("deleteMovedFromExpr"),
					TypeManager::getTypeBool(),
					BaseType::Struct::MemberVar::DefaultValue(
						sema::Expr(this->sema_buffer.createBoolValue(true, false)), true
					),
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("deleteTriviallyDeletableType"),
					TypeManager::getTypeBool(),
					BaseType::Struct::MemberVar::DefaultValue(
						sema::Expr(this->sema_buffer.createBoolValue(true, false)), true
					),
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("comptimeIfCond"),
					TypeManager::getTypeBool(),
					BaseType::Struct::MemberVar::DefaultValue(
						sema::Expr(this->sema_buffer.createBoolValue(true, false)), true
					),
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("comptimeSwitchCond"),
					TypeManager::getTypeBool(),
					BaseType::Struct::MemberVar::DefaultValue(
						sema::Expr(this->sema_buffer.createBoolValue(true, false)), true
					),
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("alreadyUnsafe"),
					TypeManager::getTypeBool(),
					BaseType::Struct::MemberVar::DefaultValue(
						sema::Expr(this->sema_buffer.createBoolValue(true, false)), true
					),
					false
				),
			}
		);



		const BaseType::Struct::ID panther_build_config_directory = this->create_builtin_struct(
			BuiltinModule::ID::BUILD,
			"PantherDirectory",
			evo::SmallVector<BaseType::Struct::MemberVar>{
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("path"),
					TypeManager::getTypeStringRef(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("isRecursive"),
					TypeManager::getTypeBool(),
					std::nullopt,
					false
				),
			}
		);



		const BaseType::Struct::ID panther_build_c_family_header = this->create_builtin_struct(
			BuiltinModule::ID::BUILD,
			"CFamilyHeader",
			evo::SmallVector<BaseType::Struct::MemberVar>{
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("path"),
					TypeManager::getTypeStringRef(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("systemIncludeDirectories"),
					this->type_manager.getOrCreateTypeInfo(
						TypeInfo(
							this->type_manager.getOrCreateArrayRef(
								BaseType::ArrayRef(
									TypeManager::getTypeStringRef(),
									evo::SmallVector<BaseType::ArrayRef::Dimension>{
										BaseType::ArrayRef::Dimension::ptr()
									},
									std::nullopt,
									false
								)
							)
						)
					),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("includeDirectories"),
					this->type_manager.getOrCreateTypeInfo(
						TypeInfo(
							this->type_manager.getOrCreateArrayRef(
								BaseType::ArrayRef(
									TypeManager::getTypeStringRef(),
									evo::SmallVector<BaseType::ArrayRef::Dimension>{
										BaseType::ArrayRef::Dimension::ptr()
									},
									std::nullopt,
									false
								)
							)
						)
					),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("isCPP"),
					TypeManager::getTypeBool(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("addIncludesToPubApi"),
					TypeManager::getTypeBool(),
					std::nullopt,
					false
				),
			}
		);


		build_module.createSymbol("PackageOptionValue", this->type_manager.createUnion(
			BaseType::Union{
				.sourceID          = BuiltinModule::ID::BUILD,
				.name              = build_module.createString("PackageOptionValue"),
				.fields            = evo::SmallVector<BaseType::Union::Field>{
					BaseType::Union::Field(build_module.createString("bool"),   TypeManager::getTypeBool()),
					BaseType::Union::Field(build_module.createString("ui8"),    TypeManager::getTypeUI8()),
					BaseType::Union::Field(build_module.createString("ui16"),   TypeManager::getTypeUI16()),
					BaseType::Union::Field(build_module.createString("ui32"),   TypeManager::getTypeUI32()),
					BaseType::Union::Field(build_module.createString("ui64"),   TypeManager::getTypeUI64()),
					BaseType::Union::Field(build_module.createString("i8"),     TypeManager::getTypeI8()),
					BaseType::Union::Field(build_module.createString("i16"),    TypeManager::getTypeI16()),
					BaseType::Union::Field(build_module.createString("i32"),    TypeManager::getTypeI32()),
					BaseType::Union::Field(build_module.createString("i64"),    TypeManager::getTypeI64()),
					BaseType::Union::Field(build_module.createString("f32"),    TypeManager::getTypeF32()),
					BaseType::Union::Field(build_module.createString("f64"),    TypeManager::getTypeF64()),
					BaseType::Union::Field(build_module.createString("string"), TypeManager::getTypeStringRef()),
				},
				.namespacedMembers = nullptr,
				.scopeLevel        = nullptr,
				.isPrivate         = false,
				.isUntagged        = false,
				.isManualLifetime  = false,
				.defCompleted      = true,
			}
		));

		const BaseType::Struct::ID panther_build_package_option = this->create_builtin_struct(
			BuiltinModule::ID::BUILD,
			"PackageOption",
			evo::SmallVector<BaseType::Struct::MemberVar>{
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("name"),
					TypeManager::getTypeStringRef(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("value"),
					this->type_manager.getOrCreateTypeInfo(
						TypeInfo(build_module.getSymbol("PackageOptionValue")->as<BaseType::ID>())
					),
					std::nullopt,
					false
				),
			}
		);

		const BaseType::Struct::ID panther_build_config_package = this->create_builtin_struct(
			BuiltinModule::ID::BUILD,
			"PantherPackage",
			evo::SmallVector<BaseType::Struct::MemberVar>{
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("path"),
					TypeManager::getTypeStringRef(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("name"),
					TypeManager::getTypeStringRef(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("warnings"),
					this->type_manager.getOrCreateTypeInfo(TypeInfo(BaseType::ID(package_warning_settings))),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("options"),
					this->type_manager.getOrCreateTypeInfo(
						TypeInfo(
							this->type_manager.getOrCreateArrayRef(
								BaseType::ArrayRef(
									this->type_manager.getOrCreateTypeInfo(
										TypeInfo(BaseType::ID(panther_build_package_option))
									),
									evo::SmallVector<BaseType::ArrayRef::Dimension>{
										BaseType::ArrayRef::Dimension::ptr()
									},
									std::nullopt,
									false
								)
							)
						)
					),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("sourceFiles"),
					this->type_manager.getOrCreateTypeInfo(
						TypeInfo(
							this->type_manager.getOrCreateArrayRef(
								BaseType::ArrayRef(
									TypeManager::getTypeStringRef(),
									evo::SmallVector<BaseType::ArrayRef::Dimension>{
										BaseType::ArrayRef::Dimension::ptr()
									},
									std::nullopt,
									false
								)
							)
						)
					),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("sourceDirectories"),
					this->type_manager.getOrCreateTypeInfo(
						TypeInfo(
							this->type_manager.getOrCreateArrayRef(
								BaseType::ArrayRef(
									this->type_manager.getOrCreateTypeInfo(
										TypeInfo(BaseType::ID(panther_build_config_directory))
									),
									evo::SmallVector<BaseType::ArrayRef::Dimension>{
										BaseType::ArrayRef::Dimension::ptr()
									},
									std::nullopt,
									false
								)
							)
						)
					),
					std::nullopt,
					false
				)
			}
		);


		const BaseType::Enum::ID architecture_type = this->create_builtin_enum(
			BuiltinModule::ID::PTHR,
			"Architecture",
			evo::SmallVector<BaseType::Enum::Enumerator>{
				BaseType::Enum::Enumerator(
					pthr_module.createString("X86_64"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(core::Target::Architecture::X86_64))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("WASM32"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(core::Target::Architecture::WASM32))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("WASM64_P32"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(core::Target::Architecture::WASM64_P32))
				),
			}
		);


		const BaseType::Enum::ID platform_type = this->create_builtin_enum(
			BuiltinModule::ID::PTHR,
			"Platform",
			evo::SmallVector<BaseType::Enum::Enumerator>{
				BaseType::Enum::Enumerator(
					pthr_module.createString("FREESTANDING"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(core::Target::Platform::FREESTANDING))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("LINUX"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(core::Target::Platform::LINUX))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("PANTHER_VM"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(core::Target::Platform::PANTHER_VM))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("WINDOWS"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(core::Target::Platform::WINDOWS))
				),
			}
		);


		const BaseType::Enum::ID mode_type = this->create_builtin_enum(
			BuiltinModule::ID::PTHR,
			"Mode",
			evo::SmallVector<BaseType::Enum::Enumerator>{
				BaseType::Enum::Enumerator(
					pthr_module.createString("DEBUG"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(Config::Mode::DEBUG))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("FAST"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(Config::Mode::FAST))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("SMALL"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(Config::Mode::SMALL))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("SAFE"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(Config::Mode::SAFE))
				),
			}
		);



		const BaseType::Enum::ID runtime_error_mode_type = this->create_builtin_enum(
			BuiltinModule::ID::PTHR,
			"RuntimeErrorMode",
			evo::SmallVector<BaseType::Enum::Enumerator>{
				BaseType::Enum::Enumerator(
					pthr_module.createString("PANIC"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(Config::RuntimeErrorMode::PANIC))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("ABORT"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(Config::RuntimeErrorMode::ABORT))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("UNREACHABLE"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(Config::RuntimeErrorMode::UNREACHABLE))
				),
			}
		);


		const BaseType::Enum::ID opt_mode_type = this->create_builtin_enum(
			BuiltinModule::ID::PTHR,
			"OptMode",
			evo::SmallVector<BaseType::Enum::Enumerator>{
				BaseType::Enum::Enumerator(
					pthr_module.createString("NONE"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(pir::OptMode::NONE))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("SPEED_MINOR"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(pir::OptMode::SPEED_MINOR))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("SPEED"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(pir::OptMode::SPEED))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("SPEED_AGRESSIVE"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(pir::OptMode::SPEED_AGRESSIVE))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("SIZE"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(pir::OptMode::SIZE))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("SIZE_AGRESSIVE"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(pir::OptMode::SIZE_AGRESSIVE))
				),
			}
		);


		const BaseType::Enum::ID windows_subsystem_type = this->create_builtin_enum(
			BuiltinModule::ID::PTHR,
			"WindowsSubsystem",
			evo::SmallVector<BaseType::Enum::Enumerator>{
				BaseType::Enum::Enumerator(
					pthr_module.createString("CONSOLE"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(Config::WindowsSubsystem::CONSOLE))
				),
				BaseType::Enum::Enumerator(
					pthr_module.createString("WINDOWS"),
					core::GenericInt::create<uint32_t>(evo::to_underlying(Config::WindowsSubsystem::WINDOWS))
				),
				// BaseType::Enum::Enumerator(
				// 	pthr_module.createString("BOOT_APPLICATION"),
				// 	core::GenericInt::create<uint32_t>(
				// 		evo::to_underlying(Config::WindowsSubsystem::BOOT_APPLICATION)
				// 	)
				// ),
				// BaseType::Enum::Enumerator(
				// 	pthr_module.createString("EFI_APPLICATION"),
				// 	core::GenericInt::create<uint32_t>(
				// 		evo::to_underlying(Config::WindowsSubsystem::EFI_APPLICATION)
				// 	)
				// ),
				// BaseType::Enum::Enumerator(
				// 	pthr_module.createString("EFI_BOOT_SERVICE_DRIVER"),
				// 	core::GenericInt::create<uint32_t>(
				// 		evo::to_underlying(Config::WindowsSubsystem::EFI_BOOT_SERVICE_DRIVER)
				// 	)
				// ),
				// BaseType::Enum::Enumerator(
				// 	pthr_module.createString("EFI_ROM"),
				// 	core::GenericInt::create<uint32_t>(evo::to_underlying(Config::WindowsSubsystem::EFI_ROM))
				// ),
				// BaseType::Enum::Enumerator(
				// 	pthr_module.createString("EFI_RUNTIME_DRIVER"),
				// 	core::GenericInt::create<uint32_t>(
				// 		evo::to_underlying(Config::WindowsSubsystem::EFI_RUNTIME_DRIVER)
				// 	)
				// ),
				// BaseType::Enum::Enumerator(
				// 	pthr_module.createString("NATIVE"),
				// 	core::GenericInt::create<uint32_t>(evo::to_underlying(Config::WindowsSubsystem::NATIVE))
				// ),
				// BaseType::Enum::Enumerator(
				// 	pthr_module.createString("POSIX"),
				// 	core::GenericInt::create<uint32_t>(evo::to_underlying(Config::WindowsSubsystem::POSIX))
				// ),
			}
		);



		const BaseType::Struct::ID panther_build_config = this->create_builtin_struct(
			BuiltinModule::ID::BUILD,
			"PantherBuildConfig",
			evo::SmallVector<BaseType::Struct::MemberVar>{
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("title"),
					TypeManager::getTypeStringRef(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("output"),
					this->type_manager.getOrCreateTypeInfo(
						TypeInfo(build_module.getSymbol("BuildOutput")->as<BaseType::ID>())
					),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("architecture"),
					this->type_manager.getOrCreateTypeInfo(TypeInfo(BaseType::ID(architecture_type))),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("platform"),
					this->type_manager.getOrCreateTypeInfo(TypeInfo(BaseType::ID(platform_type))),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("windowsSubsystem"),
					this->type_manager.getOrCreateTypeInfo(
						TypeInfo(
							BaseType::ID(windows_subsystem_type),
							evo::SmallVector<TypeInfo::Qualifier>{TypeInfo::Qualifier::createOptional()}
						)
					),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("mode"),
					this->type_manager.getOrCreateTypeInfo(TypeInfo(BaseType::ID(mode_type))),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("optMode"),
					this->type_manager.getOrCreateTypeInfo(TypeInfo(BaseType::ID(opt_mode_type))),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("numThreads"),
					TypeManager::getTypeUI32(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("runtimeErrorMode"),
					this->type_manager.getOrCreateTypeInfo(TypeInfo(BaseType::ID(runtime_error_mode_type))),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("checkedOptionals"),
					TypeManager::getTypeBool(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("checkedUnions"),
					TypeManager::getTypeBool(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("checkedIndexing"),
					TypeManager::getTypeBool(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("checkedIntegralMath"),
					TypeManager::getTypeBool(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("addDebugInfo"),
					TypeManager::getTypeBool(),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("packages"),
					this->type_manager.getOrCreateTypeInfo(
						TypeInfo(
							this->type_manager.getOrCreateArrayRef(
								BaseType::ArrayRef(
									this->type_manager.getOrCreateTypeInfo(
										TypeInfo(BaseType::ID(panther_build_config_package))
									),
									evo::SmallVector<BaseType::ArrayRef::Dimension>{
										BaseType::ArrayRef::Dimension::ptr()
									},
									std::nullopt,
									false
								)
							)
						)
					),
					std::nullopt,
					false
				),
				BaseType::Struct::MemberVar(
					AST::VarDef::Kind::VAR,
					build_module.createString("cFamilyHeaders"),
					this->type_manager.getOrCreateTypeInfo(
						TypeInfo(
							this->type_manager.getOrCreateArrayRef(
								BaseType::ArrayRef(
									this->type_manager.getOrCreateTypeInfo(
										TypeInfo(BaseType::ID(panther_build_c_family_header))
									),
									evo::SmallVector<BaseType::ArrayRef::Dimension>{
										BaseType::ArrayRef::Dimension::ptr()
									},
									std::nullopt,
									false
								)
							)
						)
					),
					std::nullopt,
					false
				),
			}
		);



		pthr_module.createSymbol("CompilerMode", this->type_manager.createEnum(
			BaseType::Enum{
				.sourceID          = BuiltinModule::ID::PTHR,
				.name              = pthr_module.createString("CompilerMode"),
				.parent            = std::nullopt,
				.enumerators       = evo::SmallVector<BaseType::Enum::Enumerator>{
					BaseType::Enum::Enumerator(
						pthr_module.createString("COMPILE"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(Config::CompilerMode::COMPILE))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("COMPILE_RUN"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(Config::CompilerMode::COMPILE_RUN))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("SCRIPT"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(Config::CompilerMode::SCRIPT))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("BUILD"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(Config::CompilerMode::BUILD))
					),
				},
				.underlyingTypeID  =
					this->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32).primitiveID(),
				.namespacedMembers = nullptr,
				.scopeLevel        = nullptr,
				.isPrivate         = false,
				.defCompleted      = true,
			}
		));




		pthr_module.createSymbol("CallingConvention", this->type_manager.createEnum(
			BaseType::Enum{
				.sourceID          = BuiltinModule::ID::PTHR,
				.name              = pthr_module.createString("CallingConvention"),
				.parent            = std::nullopt,
				.enumerators       = evo::SmallVector<BaseType::Enum::Enumerator>{
					BaseType::Enum::Enumerator(
						pthr_module.createString("FAST"),
						core::GenericInt::create<uint32_t>(
							evo::to_underlying(pir::CallingConvention::FAST)
						)
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("COLD"),
						core::GenericInt::create<uint32_t>(
							evo::to_underlying(pir::CallingConvention::COLD)
						)
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("C"),
						core::GenericInt::create<uint32_t>(
							evo::to_underlying(pir::CallingConvention::C)
						)
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("WIN_API"),
						core::GenericInt::create<uint32_t>(
							evo::to_underlying(pir::CallingConvention::WIN_API)
						)
					),
				},
				.underlyingTypeID  =
					this->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32).primitiveID(),
				.namespacedMembers = nullptr,
				.scopeLevel        = nullptr,
				.isPrivate         = false,
				.defCompleted      = true,
			}
		));



		pthr_module.createSymbol("Language", this->type_manager.createEnum(
			BaseType::Enum{
				.sourceID          = BuiltinModule::ID::PTHR,
				.name              = pthr_module.createString("Language"),
				.parent            = std::nullopt,
				.enumerators       = evo::SmallVector<BaseType::Enum::Enumerator>{
					BaseType::Enum::Enumerator(
						pthr_module.createString("PANTHER"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(BaseType::Function::ABI::PANTHER))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("C"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(BaseType::Function::ABI::C))
					),
				},
				.underlyingTypeID  =
					this->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32).primitiveID(),
				.namespacedMembers = nullptr,
				.scopeLevel        = nullptr,
				.isPrivate         = false,
				.defCompleted      = true,
			}
		));




		pthr_module.createSymbol("Warning", this->type_manager.createEnum(
			BaseType::Enum{
				.sourceID          = BuiltinModule::ID::PTHR,
				.name              = pthr_module.createString("Warning"),
				.parent            = std::nullopt,
				.enumerators       = evo::SmallVector<BaseType::Enum::Enumerator>{
					BaseType::Enum::Enumerator(
						pthr_module.createString("METHOD_CALL_ON_NON_METHOD"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(Warning::METHOD_CALL_ON_NON_METHOD))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("MEMBER_TYPE_BY_VALUE_ACCESSOR"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(Warning::MEMBER_TYPE_BY_VALUE_ACCESSOR))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("DELETE_MOVED_FROM_EXPR"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(Warning::DELETE_MOVED_FROM_EXPR))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("DELETE_TRIVIALLY_DELETABLE_TYPE"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(Warning::DELETE_TRIVIALLY_DELETABLE_TYPE))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("COMPTIME_IF_COND"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(Warning::COMPTIME_IF_COND))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("COMPTIME_SWITCH_COND"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(Warning::COMPTIME_SWITCH_COND))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("ALREADY_UNSAFE"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(Warning::ALREADY_UNSAFE))
					),
				},
				.underlyingTypeID  =
					this->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32).primitiveID(),
				.namespacedMembers = nullptr,
				.scopeLevel        = nullptr,
				.isPrivate         = false,
				.defCompleted      = true,
			}
		));




		pthr_module.createSymbol("_AtomicOrdering", this->type_manager.createEnum(
			BaseType::Enum{
				.sourceID          = BuiltinModule::ID::PTHR,
				.name              = pthr_module.createString("_AtomicOrdering"),
				.parent            = std::nullopt,
				.enumerators       = evo::SmallVector<BaseType::Enum::Enumerator>{
					BaseType::Enum::Enumerator(
						pthr_module.createString("MONOTONIC"),
						core::GenericInt::create<uint32_t>(
							evo::to_underlying(TemplateIntrinsicFunc::AtomicOrdering::MONOTONIC)
						)
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("ACQUIRE"),
						core::GenericInt::create<uint32_t>(
							evo::to_underlying(TemplateIntrinsicFunc::AtomicOrdering::ACQUIRE)
						)
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("RELEASE"),
						core::GenericInt::create<uint32_t>(
							evo::to_underlying(TemplateIntrinsicFunc::AtomicOrdering::RELEASE)
						)
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("ACQ_REL"),
						core::GenericInt::create<uint32_t>(
							evo::to_underlying(TemplateIntrinsicFunc::AtomicOrdering::ACQ_REL)
						)
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("SEQ_CST"),
						core::GenericInt::create<uint32_t>(
							evo::to_underlying(TemplateIntrinsicFunc::AtomicOrdering::SEQ_CST)
						)
					),
				},
				.underlyingTypeID  =
					this->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32).primitiveID(),
				.namespacedMembers = nullptr,
				.scopeLevel        = nullptr,
				.isPrivate         = false,
				.defCompleted      = true,
			}
		));


		pthr_module.createSymbol("_AtomicRMWOp", this->type_manager.createEnum(
			BaseType::Enum{
				.sourceID          = BuiltinModule::ID::PTHR,
				.name              = pthr_module.createString("_AtomicRMWOp"),
				.parent            = std::nullopt,
				.enumerators       = evo::SmallVector<BaseType::Enum::Enumerator>{
					BaseType::Enum::Enumerator(
						pthr_module.createString("XCHG"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(TemplateIntrinsicFunc::AtomicRMWOp::XCHG))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("ADD"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(TemplateIntrinsicFunc::AtomicRMWOp::ADD))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("SUB"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(TemplateIntrinsicFunc::AtomicRMWOp::SUB))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("AND"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(TemplateIntrinsicFunc::AtomicRMWOp::AND))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("NAND"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(TemplateIntrinsicFunc::AtomicRMWOp::NAND))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("OR"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(TemplateIntrinsicFunc::AtomicRMWOp::OR))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("XOR"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(TemplateIntrinsicFunc::AtomicRMWOp::XOR))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("MIN"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(TemplateIntrinsicFunc::AtomicRMWOp::MIN))
					),
					BaseType::Enum::Enumerator(
						pthr_module.createString("MAX"),
						core::GenericInt::create<uint32_t>(evo::to_underlying(TemplateIntrinsicFunc::AtomicRMWOp::MAX))
					),
				},
				.underlyingTypeID  =
					this->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32).primitiveID(),
				.namespacedMembers = nullptr,
				.scopeLevel        = nullptr,
				.isPrivate         = false,
				.defCompleted      = true,
			}
		));



		// $$*
		const TypeInfo::ID deducer_ptr_type_id = this->type_manager.getOrCreateTypeInfo(
			TypeInfo(
				this->type_manager.createTypeDeducer(BaseType::TypeDeducer(std::nullopt, std::nullopt)),
				evo::SmallVector<TypeInfo::Qualifier>{TypeInfo::Qualifier::createPtr()}
			)
		);

		// $$*mut
		const TypeInfo::ID deducer_mut_ptr_type_id = this->type_manager.getOrCreateTypeInfo(
			TypeInfo(
				this->type_manager.createTypeDeducer(BaseType::TypeDeducer(std::nullopt, std::nullopt)),
				evo::SmallVector<TypeInfo::Qualifier>{TypeInfo::Qualifier::createMutPtr()}
			)
		);


		//////////////////
		// _IIterator

		const BaseType::ID iterator_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IIterator"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IIterator", iterator_id);

		{
			const TypeInfo::ID iterator_type_id = this->type_manager.getOrCreateTypeInfo(TypeInfo(iterator_id));
			BaseType::Interface& iterator_type = this->type_manager.getInterface(iterator_id.interfaceID());

			iterator_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func next = (this mut) -> Void;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"next",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterator_type_id, BaseType::Function::Param::Kind::MUT)
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeInfo::VoidableID::Void()},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					true
				),

				// func get = (this) -> $$*;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"get",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterator_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{deducer_ptr_type_id},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					true
				),

				// func atEnd = (this) -> Bool;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"atEnd",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterator_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeManager::getTypeBool()},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					true
				)
			};
		}



		//////////////////
		// _IMutIterator

		const BaseType::ID mut_iterator_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IMutIterator"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IMutIterator", mut_iterator_id);

		{
			const TypeInfo::ID mut_iterator_type_id = this->type_manager.getOrCreateTypeInfo(TypeInfo(mut_iterator_id));
			BaseType::Interface& mut_iterator_type = this->type_manager.getInterface(mut_iterator_id.interfaceID());

			mut_iterator_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func next = (this mut) -> Void;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"next",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(mut_iterator_type_id, BaseType::Function::Param::Kind::MUT)
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeInfo::VoidableID::Void()},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					true
				),

				// func get = (this) -> $$*mut;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"get",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(mut_iterator_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{deducer_mut_ptr_type_id},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					true
				),

				// func atEnd = (this) -> Bool;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"atEnd",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(mut_iterator_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeManager::getTypeBool()},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					true
				)
			};
		}


		//////////////////
		// _IIterable

		const BaseType::ID iterable_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IIterable"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IIterable", iterable_id);

		{
			const TypeInfo::ID iterable_type_id = this->type_manager.getOrCreateTypeInfo(TypeInfo(iterable_id));
			BaseType::Interface& iterable_type = this->type_manager.getInterface(iterable_id.interfaceID());

			iterable_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func createIterator = (this) -> impl($$:@pthr.IIterator);
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"createIterator",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterable_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{
						this->type_manager.getOrCreateTypeInfo(
							TypeInfo(
								this->type_manager.getOrCreateInterfaceMap(
									BaseType::InterfaceMap(
										anonymous_type_deducer_type_id, iterator_id.interfaceID()
									)
								)
							)
						)
					},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					true
				),

				// func createIterator = (this mut) -> impl($$:@pthr.IMutIterator);
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"createIterator",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterable_type_id, BaseType::Function::Param::Kind::MUT)
					},
					evo::SmallVector<TypeInfo::VoidableID>{
						this->type_manager.getOrCreateTypeInfo(
							TypeInfo(
								this->type_manager.getOrCreateInterfaceMap(
									BaseType::InterfaceMap(
										anonymous_type_deducer_type_id, mut_iterator_id.interfaceID()
									)
								)
							)
						)
					},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					true
				),
			};
		}



		//////////////////
		// _IIterableRef

		const BaseType::ID iterable_ref_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IIterableRef"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IIterableRef", iterable_ref_id);

		{
			const TypeInfo::ID iterable_ref_type_id = this->type_manager.getOrCreateTypeInfo(TypeInfo(iterable_ref_id));
			BaseType::Interface& iterable_ref_type = this->type_manager.getInterface(iterable_ref_id.interfaceID());

			iterable_ref_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func createIterator = (this) -> impl($$:@pthr.IIterator);
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"createIterator",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterable_ref_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{
						this->type_manager.getOrCreateTypeInfo(
							TypeInfo(
								this->type_manager.getOrCreateInterfaceMap(
									BaseType::InterfaceMap(
										anonymous_type_deducer_type_id, iterator_id.interfaceID()
									)
								)
							)
						)
					},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					true
				),
			};
		}



		//////////////////
		// _IIterableMutRef

		const BaseType::ID iterable_mut_ref_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IIterableMutRef"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IIterableMutRef", iterable_mut_ref_id);

		{
			const TypeInfo::ID iterable_mut_ref_type_id =
				this->type_manager.getOrCreateTypeInfo(TypeInfo(iterable_mut_ref_id));

			BaseType::Interface& iterable_mut_ref_type =
				this->type_manager.getInterface(iterable_mut_ref_id.interfaceID());


			iterable_mut_ref_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func createIterator = (this) -> impl($$:@pthr.IMutIterator);
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"createIterator",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterable_mut_ref_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{
						this->type_manager.getOrCreateTypeInfo(
							TypeInfo(
								this->type_manager.getOrCreateInterfaceMap(
									BaseType::InterfaceMap(
										anonymous_type_deducer_type_id, mut_iterator_id.interfaceID()
									)
								)
							)
						)
					},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					true
				),
			};
		}


		//////////////////
		// _IIteratorRT

		const BaseType::ID iterator_rt_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IIteratorRT"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IIteratorRT", iterator_rt_id);

		{
			const TypeInfo::ID iterator_type_id = this->type_manager.getOrCreateTypeInfo(TypeInfo(iterator_rt_id));
			BaseType::Interface& iterator_type = this->type_manager.getInterface(iterator_rt_id.interfaceID());

			iterator_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func next = (this mut) #rt -> Void;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"next",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterator_type_id, BaseType::Function::Param::Kind::MUT)
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeInfo::VoidableID::Void()},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					false,
					true
				),

				// func get = (this) #rt -> $$*;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"get",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterator_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{deducer_ptr_type_id},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					false,
					true
				),

				// func atEnd = (this) #rt -> Bool;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"atEnd",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterator_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeManager::getTypeBool()},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					false,
					true
				)
			};
		}



		//////////////////
		// _IMutIteratorRT

		const BaseType::ID mut_iterator_rt_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IMutIteratorRT"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IMutIteratorRT", mut_iterator_rt_id);

		{
			const TypeInfo::ID mut_iterator_type_id =
				this->type_manager.getOrCreateTypeInfo(TypeInfo(mut_iterator_rt_id));

			BaseType::Interface& mut_iterator_type = this->type_manager.getInterface(mut_iterator_rt_id.interfaceID());

			mut_iterator_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func next = (this mut) #rt -> Void;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"next",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(mut_iterator_type_id, BaseType::Function::Param::Kind::MUT)
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeInfo::VoidableID::Void()},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					false,
					true
				),

				// func get = (this) #rt -> $$*mut;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"get",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(mut_iterator_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{deducer_mut_ptr_type_id},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					false,
					true
				),

				// func atEnd = (this) #rt -> Bool;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"atEnd",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(mut_iterator_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeManager::getTypeBool()},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					false,
					true
				)
			};
		}


		//////////////////
		// _IIterableRT

		const BaseType::ID iterable_rt_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IIterableRT"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IIterableRT", iterable_rt_id);

		{
			const TypeInfo::ID iterable_rt_type_id = this->type_manager.getOrCreateTypeInfo(TypeInfo(iterable_rt_id));
			BaseType::Interface& iterable_rt_type = this->type_manager.getInterface(iterable_rt_id.interfaceID());

			iterable_rt_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func createIterator = (this) #rt -> impl($$:@pthr.IIterator);
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"createIterator",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterable_rt_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{
						this->type_manager.getOrCreateTypeInfo(
							TypeInfo(
								this->type_manager.getOrCreateInterfaceMap(
									BaseType::InterfaceMap(
										anonymous_type_deducer_type_id, iterator_rt_id.interfaceID()
									)
								)
							)
						)
					},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					false,
					true
				),

				// func createIterator = (this mut) #rt -> impl($$:@pthr.IMutIterator);
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"createIterator",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterable_rt_type_id, BaseType::Function::Param::Kind::MUT)
					},
					evo::SmallVector<TypeInfo::VoidableID>{
						this->type_manager.getOrCreateTypeInfo(
							TypeInfo(
								this->type_manager.getOrCreateInterfaceMap(
									BaseType::InterfaceMap(
										anonymous_type_deducer_type_id, mut_iterator_rt_id.interfaceID()
									)
								)
							)
						)
					},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					false,
					true
				),
			};
		}



		//////////////////
		// _IIterableRefRT

		const BaseType::ID iterable_rt_ref_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IIterableRefRT"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IIterableRefRT", iterable_rt_ref_id);

		{
			const TypeInfo::ID iterable_rt_ref_type_id =
				this->type_manager.getOrCreateTypeInfo(TypeInfo(iterable_rt_ref_id));

			BaseType::Interface& iterable_rt_ref_type =
				this->type_manager.getInterface(iterable_rt_ref_id.interfaceID());


			iterable_rt_ref_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func createIterator = (this) #rt -> impl($$:@pthr.IIteratorRT);
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"createIterator",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterable_rt_ref_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{
						this->type_manager.getOrCreateTypeInfo(
							TypeInfo(
								this->type_manager.getOrCreateInterfaceMap(
									BaseType::InterfaceMap(
										anonymous_type_deducer_type_id, iterator_rt_id.interfaceID()
									)
								)
							)
						)
					},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					false,
					true
				),
			};
		}



		//////////////////
		// _IIterableMutRefRT

		const BaseType::ID iterable_rt_mut_ref_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IIterableMutRefRT"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IIterableMutRefRT", iterable_rt_mut_ref_id);

		{
			const TypeInfo::ID iterable_rt_mut_ref_type_id =
				this->type_manager.getOrCreateTypeInfo(TypeInfo(iterable_rt_mut_ref_id));

			BaseType::Interface& iterable_rt_mut_ref_type =
				this->type_manager.getInterface(iterable_rt_mut_ref_id.interfaceID());


			iterable_rt_mut_ref_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func createIterator = (this) #rt -> impl($$:@pthr.IMutIteratorRT);
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"createIterator",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterable_rt_mut_ref_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{
						this->type_manager.getOrCreateTypeInfo(
							TypeInfo(
								this->type_manager.getOrCreateInterfaceMap(
									BaseType::InterfaceMap(
										anonymous_type_deducer_type_id, mut_iterator_rt_id.interfaceID()
									)
								)
							)
						)
					},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					false,
					true
				),
			};
		}


		//////////////////
		// _IIteratorCT

		const BaseType::ID iterator_ct_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IIteratorCT"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IIteratorCT", iterator_ct_id);

		{
			const TypeInfo::ID iterator_type_id = this->type_manager.getOrCreateTypeInfo(TypeInfo(iterator_ct_id));
			BaseType::Interface& iterator_type = this->type_manager.getInterface(iterator_ct_id.interfaceID());

			iterator_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func next = (this mut) #rt -> Void;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"next",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterator_type_id, BaseType::Function::Param::Kind::MUT)
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeInfo::VoidableID::Void()},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					false
				),

				// func get = (this) #rt -> $$*;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"get",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterator_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{deducer_ptr_type_id},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					false
				),

				// func atEnd = (this) #rt -> Bool;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"atEnd",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterator_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeManager::getTypeBool()},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					false
				)
			};
		}



		//////////////////
		// _IMutIteratorCT

		const BaseType::ID mut_iterator_ct_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IMutIteratorCT"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IMutIteratorCT", mut_iterator_ct_id);

		{
			const TypeInfo::ID mut_iterator_type_id =
				this->type_manager.getOrCreateTypeInfo(TypeInfo(mut_iterator_ct_id));

			BaseType::Interface& mut_iterator_type = this->type_manager.getInterface(mut_iterator_ct_id.interfaceID());

			mut_iterator_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func next = (this mut) #rt -> Void;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"next",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(mut_iterator_type_id, BaseType::Function::Param::Kind::MUT)
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeInfo::VoidableID::Void()},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					false
				),

				// func get = (this) #rt -> $$*mut;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"get",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(mut_iterator_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{deducer_mut_ptr_type_id},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					false
				),

				// func atEnd = (this) #rt -> Bool;
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"atEnd",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(mut_iterator_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeManager::getTypeBool()},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					false
				)
			};
		}


		//////////////////
		// _IIterableCT

		const BaseType::ID iterable_ct_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IIterableCT"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IIterableCT", iterable_ct_id);

		{
			const TypeInfo::ID iterable_ct_type_id = this->type_manager.getOrCreateTypeInfo(TypeInfo(iterable_ct_id));
			BaseType::Interface& iterable_ct_type = this->type_manager.getInterface(iterable_ct_id.interfaceID());

			iterable_ct_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func createIterator = (this) #rt -> impl($$:@pthr.IIterator);
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"createIterator",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterable_ct_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{
						this->type_manager.getOrCreateTypeInfo(
							TypeInfo(
								this->type_manager.getOrCreateInterfaceMap(
									BaseType::InterfaceMap(
										anonymous_type_deducer_type_id, iterator_ct_id.interfaceID()
									)
								)
							)
						)
					},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					false
				),

				// func createIterator = (this mut) #rt -> impl($$:@pthr.IMutIterator);
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"createIterator",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterable_ct_type_id, BaseType::Function::Param::Kind::MUT)
					},
					evo::SmallVector<TypeInfo::VoidableID>{
						this->type_manager.getOrCreateTypeInfo(
							TypeInfo(
								this->type_manager.getOrCreateInterfaceMap(
									BaseType::InterfaceMap(
										anonymous_type_deducer_type_id, mut_iterator_ct_id.interfaceID()
									)
								)
							)
						)
					},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					false
				),
			};
		}



		//////////////////
		// _IIterableRefCT

		const BaseType::ID iterable_ct_ref_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IIterableRefCT"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IIterableRefCT", iterable_ct_ref_id);

		{
			const TypeInfo::ID iterable_ct_ref_type_id =
				this->type_manager.getOrCreateTypeInfo(TypeInfo(iterable_ct_ref_id));

			BaseType::Interface& iterable_ct_ref_type =
				this->type_manager.getInterface(iterable_ct_ref_id.interfaceID());


			iterable_ct_ref_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func createIterator = (this) #rt -> impl($$:@pthr.IIteratorCT);
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"createIterator",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterable_ct_ref_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{
						this->type_manager.getOrCreateTypeInfo(
							TypeInfo(
								this->type_manager.getOrCreateInterfaceMap(
									BaseType::InterfaceMap(
										anonymous_type_deducer_type_id, iterator_ct_id.interfaceID()
									)
								)
							)
						)
					},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					false
				),
			};
		}



		//////////////////
		// _IIterableMutRefCT

		const BaseType::ID iterable_ct_mut_ref_id = this->type_manager.createInterface(
			BaseType::Interface(
				BuiltinModule::ID::PTHR,
				pthr_module.createString("_IIterableMutRefCT"),
				std::nullopt,
				std::nullopt,
				false,
				false
			)
		);

		pthr_module.createSymbol("_IIterableMutRefCT", iterable_ct_mut_ref_id);

		{
			const TypeInfo::ID iterable_ct_mut_ref_type_id =
				this->type_manager.getOrCreateTypeInfo(TypeInfo(iterable_ct_mut_ref_id));

			BaseType::Interface& iterable_ct_mut_ref_type =
				this->type_manager.getInterface(iterable_ct_mut_ref_id.interfaceID());


			iterable_ct_mut_ref_type.methods = evo::SmallVector<evo::Variant<sema::Func::ID, sema::TemplatedFunc::ID>>{
				// func createIterator = (this) #rt -> impl($$:@pthr.IMutIteratorCT);
				this->create_builtin_interface_method(
					BuiltinModule::ID::PTHR,
					"createIterator",
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(iterable_ct_mut_ref_type_id, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{
						this->type_manager.getOrCreateTypeInfo(
							TypeInfo(
								this->type_manager.getOrCreateInterfaceMap(
									BaseType::InterfaceMap(
										anonymous_type_deducer_type_id, mut_iterator_ct_id.interfaceID()
									)
								)
							)
						)
					},
					evo::SmallVector<sema::Func::Param>{sema::Func::Param(pthr_module_this_string, std::nullopt)},
					true,
					false
				),
			};
		}



		///////////////////////////////////
		// @config

		this->create_builtin_def_var(
			BuiltinModule::ID::CONFIG,
			"compilerMode",
			this->type_manager.getOrCreateTypeInfo(TypeInfo(pthr_module.getSymbol("CompilerMode")->as<BaseType::ID>())),
			sema::Expr(
				this->sema_buffer.createIntValue(
					core::GenericInt::create<uint32_t>(evo::to_underlying(this->getConfig().compilerMode)),
					this->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32)
				)
			)
		);

		this->create_builtin_def_var(
			BuiltinModule::ID::CONFIG,
			"architecture",
			this->type_manager.getOrCreateTypeInfo(TypeInfo(pthr_module.getSymbol("Architecture")->as<BaseType::ID>())),
			sema::Expr(
				this->sema_buffer.createIntValue(
					core::GenericInt::create<uint32_t>(static_cast<uint32_t>(this->getConfig().target.architecture)),
					this->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32)
				)
			)
		);

		this->create_builtin_def_var(
			BuiltinModule::ID::CONFIG,
			"platform",
			this->type_manager.getOrCreateTypeInfo(TypeInfo(pthr_module.getSymbol("Platform")->as<BaseType::ID>())),
			sema::Expr(
				this->sema_buffer.createIntValue(
					core::GenericInt::create<uint32_t>(static_cast<uint32_t>(this->getConfig().target.platform)),
					this->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32)
				)
			)
		);


		{
			const TypeInfo::ID config_windows_subsystem_type_id = this->type_manager.getOrCreateTypeInfo(
				TypeInfo(
					pthr_module.getSymbol("WindowsSubsystem")->as<BaseType::ID>(),
					evo::SmallVector<TypeInfo::Qualifier>{TypeInfo::Qualifier::createOptional()}
				)
			);

			const sema::Expr config_windows_subsystem_expr = [&]() -> sema::Expr {
				if(this->getConfig().windowsSubsystem.has_value()){
					return sema::Expr(
						this->sema_buffer.createConversionToOptional(
							sema::Expr(
								this->sema_buffer.createIntValue(
									core::GenericInt::create<uint32_t>(
										evo::to_underlying(*this->getConfig().windowsSubsystem)
									),
									this->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32)
								)
							),
							config_windows_subsystem_type_id
						)
					);

				}else{
					return sema::Expr(
						this->sema_buffer.createDefaultNew(config_windows_subsystem_type_id, true, sema::Location(0, 0))
					);
				}
			}();

			this->create_builtin_def_var(
				BuiltinModule::ID::CONFIG,
				"windowsSubsystem",
				config_windows_subsystem_type_id,
				config_windows_subsystem_expr
			);
		}

		this->create_builtin_def_var(
			BuiltinModule::ID::CONFIG,
			"mode",
			this->type_manager.getOrCreateTypeInfo(TypeInfo(BaseType::ID(mode_type))),
			sema::Expr(
				this->sema_buffer.createIntValue(
					core::GenericInt::create<uint32_t>(evo::to_underlying(this->getConfig().mode)),
					this->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32)
				)
			)
		);

		this->create_builtin_def_var(
			BuiltinModule::ID::CONFIG,
			"optMode",
			this->type_manager.getOrCreateTypeInfo(TypeInfo(BaseType::ID(opt_mode_type))),
			sema::Expr(
				this->sema_buffer.createIntValue(
					core::GenericInt::create<uint32_t>(evo::to_underlying(this->getConfig().optMode)),
					this->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32)
				)
			)
		);

		this->create_builtin_def_var(
			BuiltinModule::ID::CONFIG,
			"includeDebugInfo",
			TypeManager::getTypeBool(),
			sema::Expr(this->sema_buffer.createBoolValue(this->getConfig().includeDebugInfo, false))
		);

	}


	auto Context::init_comptime_execution_engine_funcs() -> void {
		SemaToPIR::Data::ComptimeExecutionEngineFuncs& comptime_execution_engine_funcs = 
			this->sema_to_pir_data.getComptimeExecutionEngineFuncs();


		comptime_execution_engine_funcs.print = this->pir_module.createExternalFunction(
			"@_ctPrint",
			evo::SmallVector<pir::Parameter>{pir::Parameter("str", pir::Module::createPtrType())},
			pir::CallingConvention::C,
			pir::Linkage::EXTERNAL,
			pir::Module::createVoidType()
		);
		this->execution_engine.registerExternFunc(
			comptime_execution_engine_funcs.print,
			[](PantherBuildConfig::StringRef* str) -> void { evo::print(static_cast<std::string_view>(*str)); }
		);


		comptime_execution_engine_funcs.println = this->pir_module.createExternalFunction(
			"@_ctPrintln",
			evo::SmallVector<pir::Parameter>{pir::Parameter("str", pir::Module::createPtrType())},
			pir::CallingConvention::C,
			pir::Linkage::EXTERNAL,
			pir::Module::createVoidType()
		);
		this->execution_engine.registerExternFunc(
			comptime_execution_engine_funcs.println,
			[](PantherBuildConfig::StringRef* str) -> void { evo::println(static_cast<std::string_view>(*str)); }
		);


		comptime_execution_engine_funcs.get_integer_type_id = this->pir_module.createExternalFunction(
			"@_ctGetIntegerTypeID",
			evo::SmallVector<pir::Parameter>{
				pir::Parameter("context", pir::Module::createPtrType()),
				pir::Parameter("width", pir::Module::createUnsignedType(32)),
				pir::Parameter("is_unsigned", pir::Module::createBoolType())
			},
			pir::CallingConvention::C,
			pir::Linkage::EXTERNAL,
			pir::Module::createUnsignedType(32)
		);
		this->execution_engine.registerExternFunc(
			comptime_execution_engine_funcs.get_integer_type_id,
			[](Context* context, uint32_t width, bool is_unsigned) -> uint32_t {
				const BaseType::ID primitive_type_id = [&]() -> BaseType::ID {
					if(is_unsigned){
						return context->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, width);
					}else{
						return context->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_I_N, width);
					}
				}();

				const TypeInfo::ID type_id = context->type_manager.getOrCreateTypeInfo(TypeInfo(primitive_type_id));

				return type_id.get();
			}
		);


		comptime_execution_engine_funcs.alloc = this->pir_module.createExternalFunction(
			"@_ctAlloc",
			evo::SmallVector<pir::Parameter>{
				pir::Parameter("context", pir::Module::createPtrType()),
				pir::Parameter("size", pir::Module::createUnsignedType(sizeof(void*) * 8)),
				pir::Parameter("alignment", pir::Module::createUnsignedType(32)),
			},
			pir::CallingConvention::C,
			pir::Linkage::EXTERNAL,
			pir::Module::createPtrType()
		);
		this->execution_engine.registerExternFunc(
			comptime_execution_engine_funcs.alloc,
			[](Context* context, size_t size, uint32_t alignment) -> void* {
				if(std::has_single_bit(alignment) == false){ return nullptr; }

				void* const ptr = [&]() -> void* {
					#if defined(EVO_PLATFORM_WINDOWS)
						return _aligned_malloc(size, size_t(alignment));
					#else
						return std::aligned_alloc(size_t(alignment), size);
					#endif
				}();

				context->comptime_context.get_data().add_allocation(ptr);

				return ptr;
			}
		);

		comptime_execution_engine_funcs.dealloc = this->pir_module.createExternalFunction(
			"@_ctDealloc",
			evo::SmallVector<pir::Parameter>{
				pir::Parameter("context", pir::Module::createPtrType()),
				pir::Parameter("ptr", pir::Module::createPtrType()),
			},
			pir::CallingConvention::C,
			pir::Linkage::EXTERNAL,
			pir::Module::createBoolType()
		);
		this->execution_engine.registerExternFunc(
			comptime_execution_engine_funcs.dealloc,
			[](Context* context, void* ptr) -> bool {
				ContextComptimeContext::Data& data = context->comptime_context.get_data();

				auto alloc_find = data.allocations_currently_allocated.find(ptr);

				if(alloc_find == data.allocations_currently_allocated.end()){
					context->emitError(
						"Called `@ctDealloc` with a pointer that wasn't allocated by `@ctAlloc`",
						Diagnostic::Location::NONE
					);
					return true;
				}

				if(alloc_find->second == false){
					context->emitError(
						"Called `@ctDealloc` with a pointer that was already deallocated",
						Diagnostic::Location::NONE
					);
					return true;
				}
				
				alloc_find->second = false;

				data.num_allocations_allocated -= 1;

				#if defined(EVO_PLATFORM_WINDOWS)
					_aligned_free(ptr);
				#else
					std::free(ptr);
				#endif

				return false;
			}
		);


		comptime_execution_engine_funcs.make_comptime_buffer = this->pir_module.createExternalFunction(
			"@makeComptimeBuffer",
			evo::SmallVector<pir::Parameter>{
				pir::Parameter("context", pir::Module::createPtrType()),
				pir::Parameter("buffer_ptr", pir::Module::createPtrType()),
				pir::Parameter("typeID", pir::Module::createUnsignedType(32)),
				pir::Parameter("output", pir::Module::createPtrType())
			},
			pir::CallingConvention::C,
			pir::Linkage::EXTERNAL,
			pir::Module::createBoolType()
		);
		struct ArrayProxyUnknownType{
			void* data;
			size_t size;
		};
		this->execution_engine.registerExternFunc(
			comptime_execution_engine_funcs.make_comptime_buffer,
			[](
				Context* context,
				ArrayProxyUnknownType* buffer,
				BaseType::ArrayRef::ID array_ref_id,
				ArrayProxyUnknownType* output
			) -> bool {
				ContextComptimeContext::Data& data = context->comptime_context.get_data();

				const BaseType::ArrayRef& array_ref_type = context->getTypeManager().getArrayRef(array_ref_id);
				const TypeInfo::ID created_global_type_id = context->getTypeManager().getOrCreateTypeInfo(
					TypeInfo(
						context->getTypeManager().getOrCreateArray(
							BaseType::Array(
								array_ref_type.elementTypeID,
								evo::SmallVector<uint64_t>{buffer->size},
								std::nullopt
							)
						)
					)
				);

				const size_t elem_num_bytes = context->getTypeManager().numBytes(array_ref_type.elementTypeID);

				const evo::Result<sema::Expr> created_expr = data.semantic_analyzer->genericValueToSemaExpr(
					core::GenericValue::fromData(
						evo::ArrayProxy<std::byte>((std::byte*)buffer->data, buffer->size * elem_num_bytes)
					),
					created_global_type_id,
					data.ptr_arg_datas,
					false,
					data.call_location
				);
				if(created_expr.isError()){ return true; }

				auto sema_to_pir = SemaToPIR(*context, context->pir_module, context->sema_to_pir_data); 
				const pir::GlobalVar::ID global_buffer = sema_to_pir.createGlobalBuffer(
					created_expr.value(), created_global_type_id
				);

				const std::byte* buffer_ptr =
					context->execution_engine.getOrLowerGlobalVarValue(global_buffer).dataRange().data();
				*output = ArrayProxyUnknownType((void*)buffer_ptr, buffer->size);

				return false;
			}
		);
	}


	auto Context::deinit_comptime_execution_engine_funcs() -> void {
		SemaToPIR::Data::ComptimeExecutionEngineFuncs& comptime_execution_engine_funcs = 
			this->sema_to_pir_data.getComptimeExecutionEngineFuncs();
			
		this->execution_engine.unregisterExternFunc(comptime_execution_engine_funcs.print);
		this->pir_module.deleteExternalFunction(comptime_execution_engine_funcs.print);

		this->execution_engine.unregisterExternFunc(comptime_execution_engine_funcs.println);
		this->pir_module.deleteExternalFunction(comptime_execution_engine_funcs.println);

		this->execution_engine.unregisterExternFunc(comptime_execution_engine_funcs.get_integer_type_id);
		this->pir_module.deleteExternalFunction(comptime_execution_engine_funcs.get_integer_type_id);

		this->execution_engine.unregisterExternFunc(comptime_execution_engine_funcs.alloc);
		this->pir_module.deleteExternalFunction(comptime_execution_engine_funcs.alloc);

		this->execution_engine.unregisterExternFunc(comptime_execution_engine_funcs.dealloc);
		this->pir_module.deleteExternalFunction(comptime_execution_engine_funcs.dealloc);

		this->execution_engine.unregisterExternFunc(comptime_execution_engine_funcs.make_comptime_buffer);
		this->pir_module.deleteExternalFunction(comptime_execution_engine_funcs.make_comptime_buffer);
	}



	auto Context::init_panther_vm_execution_engine_funcs() -> void {
		const pir::ExternalFunction::ID panther_vm_mem_page_alloc = [&]() -> pir::ExternalFunction::ID {
			const std::optional<pir::ExternalFunction::ID> lookup =
				this->pir_module.lookupExternalFunction("pantherVMMemPageAlloc");
			if(lookup.has_value()){ return *lookup; }

			return this->pir_module.createExternalFunction(
				"pantherVMMemPageAlloc",
				evo::SmallVector<pir::Parameter>{
					pir::Parameter("size", pir::Module::createUnsignedType(sizeof(size_t) * 8)),
					pir::Parameter("alignment", pir::Module::createUnsignedType(32))
				},
				pir::CallingConvention::C,
				pir::Linkage::EXTERNAL,
				pir::Module::createPtrType()
			);
		}();
		this->execution_engine.registerExternFunc(
			panther_vm_mem_page_alloc,
			[](size_t size, uint32_t alignment) -> void* {
				PantherVMContext& panther_vm_context = panther_vm_context_lookup.get_current_context();

				void* const ptr = core::memPageAlloc(size, alignment);
				panther_vm_context.mark_alloc(ptr, size);
				return ptr;
			}
		);



		const pir::ExternalFunction::ID panther_vm_mem_page_dealloc = [&]() -> pir::ExternalFunction::ID {
			const std::optional<pir::ExternalFunction::ID> lookup =
				this->pir_module.lookupExternalFunction("pantherVMMemPageDealloc");
			if(lookup.has_value()){ return *lookup; }

			return this->pir_module.createExternalFunction(
				"pantherVMMemPageDealloc",
				evo::SmallVector<pir::Parameter>{
					pir::Parameter("buffer_data", pir::Module::createPtrType()),
					pir::Parameter("buffer_size", pir::Module::createUnsignedType(sizeof(size_t) * 8)),
					pir::Parameter("ERR", pir::Module::createPtrType())
				},
				pir::CallingConvention::C,
				pir::Linkage::EXTERNAL,
				pir::Module::createBoolType()
			);
		}();
		this->execution_engine.registerExternFunc(
			panther_vm_mem_page_dealloc,
			[](void* buffer_ptr, size_t buffer_size, PantherVMContext::MarkDeallocError* dealloc_error) -> bool {
				PantherVMContext& panther_vm_context = panther_vm_context_lookup.get_current_context();

				const evo::Expected<void, PantherVMContext::MarkDeallocError> dealloc_res =
					panther_vm_context.mark_dealloc(buffer_ptr);
				if(dealloc_res.has_value() == false){
					*dealloc_error = dealloc_res.error();
					return true;
				}

				core::memPageDealloc(buffer_ptr, buffer_size);
				return false;
			}
		);


		const pir::ExternalFunction::ID panther_vm_file_write = [&]() -> pir::ExternalFunction::ID {
			const std::optional<pir::ExternalFunction::ID> lookup =
				this->pir_module.lookupExternalFunction("pantherVMFileWrite");
			if(lookup.has_value()){ return *lookup; }

			return this->pir_module.createExternalFunction(
				"pantherVMFileWrite",
				evo::SmallVector<pir::Parameter>{
					pir::Parameter("file_handle", pir::Module::createUnsignedType(32)),
					pir::Parameter("buffer_data", pir::Module::createPtrType()),
					pir::Parameter("buffer_size", pir::Module::createUnsignedType(sizeof(size_t) * 8)),
					pir::Parameter("ERR", pir::Module::createPtrType())
				},
				pir::CallingConvention::C,
				pir::Linkage::EXTERNAL,
				pir::Module::createBoolType()
			);
		}();
		enum class FileWriteError : uint32_t {
			INVALID_HANDLE = 0,
			FILE_NOT_WRITABLE = 1,
		};
		this->execution_engine.registerExternFunc(
			panther_vm_file_write,
			[](uint32_t file_handle, char* str_ptr, size_t str_size, FileWriteError* err) -> bool {
				switch(file_handle){
					case 0: { // STDIN
						*err = FileWriteError::FILE_NOT_WRITABLE;
						return true;
					} break;

					case 1: { // STDOUT
						evo::printStdout(std::string_view(str_ptr, str_size));
						return false;
					} break;

					case 2: { // STDERR
						evo::printStderr(std::string_view(str_ptr, str_size));
						return false;
					} break;

					default: {
						*err = FileWriteError::INVALID_HANDLE;
						return true;
					} break;
				}
			}
		);


		const pir::ExternalFunction::ID panther_vm_num_cpus = [&]() -> pir::ExternalFunction::ID {
			const std::optional<pir::ExternalFunction::ID> lookup =
				this->pir_module.lookupExternalFunction("pantherVMNumCPUs");
			if(lookup.has_value()){ return *lookup; }

			return this->pir_module.createExternalFunction(
				"pantherVMNumCPUs",
				evo::SmallVector<pir::Parameter>{},
				pir::CallingConvention::C,
				pir::Linkage::EXTERNAL,
				pir::Module::createUnsignedType(32)
			);
		}();
		this->execution_engine.registerExternFunc(
			panther_vm_num_cpus, []() -> uint32_t { return std::thread::hardware_concurrency(); }
		);
	}





	auto Context::init_intrinsic_infos() -> void {
		this->init_builtin_modules();

		IntrinsicFunc::initLookupTableIfNeeded();
		TemplateIntrinsicFunc::initLookupTableIfNeeded();

		const auto create_func_type = [&](
			evo::SmallVector<BaseType::Function::Param>&& params,
			evo::SmallVector<TypeInfo::VoidableID>&& returns,
			evo::SmallVector<TypeInfo::VoidableID>&& error_returns,
			bool allowed_in_comptime,
			bool allowed_in_runtime
		) -> TypeInfo::ID {
			const BaseType::ID created_func_base_type = type_manager.getOrCreateFunction(
				BaseType::Function(
					std::move(params),
					std::move(returns),
					std::move(error_returns),
					BaseType::Function::Attributes{
						.isComptime        = allowed_in_comptime,
						.isRuntime         = allowed_in_runtime,
						.isUnsafe          = false,
						.isNoReturn        = false,
						.callingConvention = pir::CallingConvention::DEFAULT,
						.abi               = BaseType::Function::ABI::PANTHER,
					},
					false,
					false
				)
			);

			return type_manager.getOrCreateTypeInfo(TypeInfo(created_func_base_type));
		};



		this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::ABORT))] = IntrinsicFuncInfo{
			.typeID = create_func_type(
				evo::SmallVector<BaseType::Function::Param>{},
				evo::SmallVector<TypeInfo::VoidableID>{TypeInfo::VoidableID::Void()},
				evo::SmallVector<TypeInfo::VoidableID>{},
				true,
				true
			),
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};
			
		this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::BREAKPOINT))] = IntrinsicFuncInfo{
			.typeID = create_func_type(
				evo::SmallVector<BaseType::Function::Param>{},
				evo::SmallVector<TypeInfo::VoidableID>{TypeInfo::VoidableID::Void()},
				evo::SmallVector<TypeInfo::VoidableID>{},
				true,
				true
			),
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::PANIC))] = IntrinsicFuncInfo{
			.typeID = create_func_type(
				evo::SmallVector<BaseType::Function::Param>{
					BaseType::Function::Param(TypeManager::getTypeStringRef(), BaseType::Function::Param::Kind::READ)
				},
				evo::SmallVector<TypeInfo::VoidableID>{TypeInfo::VoidableID::Void()},
				evo::SmallVector<TypeInfo::VoidableID>{},
				true,
				true
			),
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript = true, .allowedInBuild = true,
		};

		this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::ENTRY))] = 
			IntrinsicFuncInfo{
				.typeID = create_func_type(
					evo::SmallVector<BaseType::Function::Param>{},
					evo::SmallVector<TypeInfo::VoidableID>{TypeManager::getTypeUI8()},
					evo::SmallVector<TypeInfo::VoidableID>{},
					true,
					true
				),
				.allowedInComptime = false, .allowedInRuntime = true,
				.allowedInCompile  = true,  .allowedInScript = false, .allowedInBuild = false,
			};

		this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::IS_COMPTIME))] = IntrinsicFuncInfo{
			.typeID = create_func_type(
				evo::SmallVector<BaseType::Function::Param>{},
				evo::SmallVector<TypeInfo::VoidableID>{TypeManager::getTypeBool()},
				evo::SmallVector<TypeInfo::VoidableID>{},
				true,
				true
			),
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript = true, .allowedInBuild = true,
		};


		this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::CT_PRINT))] = IntrinsicFuncInfo{
			.typeID = create_func_type(
				evo::SmallVector<BaseType::Function::Param>{
					BaseType::Function::Param(TypeManager::getTypeStringRef(), BaseType::Function::Param::Kind::READ)
				},
				evo::SmallVector<TypeInfo::VoidableID>{TypeInfo::VoidableID::Void()},
				evo::SmallVector<TypeInfo::VoidableID>{},
				true,
				true
			),
			.allowedInComptime = true, .allowedInRuntime = false,
			.allowedInCompile  = true, .allowedInScript = true,  .allowedInBuild = true,
		};

		this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::CT_PRINTLN))] = IntrinsicFuncInfo{
			.typeID = create_func_type(
				evo::SmallVector<BaseType::Function::Param>{
					BaseType::Function::Param(TypeManager::getTypeStringRef(), BaseType::Function::Param::Kind::READ)
				},
				evo::SmallVector<TypeInfo::VoidableID>{TypeInfo::VoidableID::Void()},
				evo::SmallVector<TypeInfo::VoidableID>{},
				true,
				true
			),
			.allowedInComptime = true, .allowedInRuntime = false,
			.allowedInCompile  = true, .allowedInScript = true,  .allowedInBuild = true,
		};


		this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::CT_ALLOC))] =
			IntrinsicFuncInfo{
				.typeID = create_func_type(
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(TypeManager::getTypeUSize(), BaseType::Function::Param::Kind::READ),
						BaseType::Function::Param(TypeManager::getTypeUI32(), BaseType::Function::Param::Kind::READ),
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeManager::getTypeRawPtr()},
					evo::SmallVector<TypeInfo::VoidableID>{},
					true,
					true
				),
				.allowedInComptime = true, .allowedInRuntime = false,
				.allowedInCompile  = true, .allowedInScript = true,  .allowedInBuild = true,
			};

		this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::CT_DEALLOC))] =
			IntrinsicFuncInfo{
				.typeID = create_func_type(
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(TypeManager::getTypeRawPtr(), BaseType::Function::Param::Kind::READ),
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeInfo::VoidableID::Void()},
					evo::SmallVector<TypeInfo::VoidableID>{},
					true,
					true
				),
				.allowedInComptime = true, .allowedInRuntime = false,
				.allowedInCompile  = true, .allowedInScript = true,  .allowedInBuild = true,
			};

		this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::CT_GET_INTEGER_TYPE_ID))] =
			IntrinsicFuncInfo{
				.typeID = create_func_type(
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(TypeManager::getTypeUI32(), BaseType::Function::Param::Kind::READ),
						BaseType::Function::Param(TypeManager::getTypeBool(), BaseType::Function::Param::Kind::READ),
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeManager::getTypeTypeID()},
					evo::SmallVector<TypeInfo::VoidableID>{},
					true,
					true
				),
				.allowedInComptime = true, .allowedInRuntime = false,
				.allowedInCompile  = true, .allowedInScript = true,  .allowedInBuild = true,
			};


		{
			const BuiltinModule& builtin_module_build = this->source_manager[BuiltinModule::ID::BUILD];

			const TypeInfo::ID panther_build_config = this->type_manager.getOrCreateTypeInfo(
				TypeInfo(builtin_module_build.getSymbol("PantherBuildConfig")->as<BaseType::ID>())
			);

			this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::CREATE_PANTHER_BUILD))] = 
			IntrinsicFuncInfo{
				.typeID = create_func_type(
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(panther_build_config, BaseType::Function::Param::Kind::READ)
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeManager::getTypeBool()},
					evo::SmallVector<TypeInfo::VoidableID>{},
					false,
					true
				),
				.allowedInComptime = false, .allowedInRuntime = true,
				.allowedInCompile  = false, .allowedInScript  = false, .allowedInBuild = true,
			};
		}

		this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::COMPILER_EXECUTABLE_DIRECTORY))] = 
			IntrinsicFuncInfo{
				.typeID = create_func_type(
					evo::SmallVector<BaseType::Function::Param>{},
					evo::SmallVector<TypeInfo::VoidableID>{TypeManager::getTypeStringRef()},
					evo::SmallVector<TypeInfo::VoidableID>{},
					true,
					true
				),
				.allowedInComptime = true, .allowedInRuntime = true,
				.allowedInCompile  = true, .allowedInScript = true, .allowedInBuild = true,
			};


		this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::COMPILE_WORKING_DIRECTORY))] = 
			IntrinsicFuncInfo{
				.typeID = create_func_type(
					evo::SmallVector<BaseType::Function::Param>{},
					evo::SmallVector<TypeInfo::VoidableID>{TypeManager::getTypeStringRef()},
					evo::SmallVector<TypeInfo::VoidableID>{},
					true,
					true
				),
				.allowedInComptime = true, .allowedInRuntime = true,
				.allowedInCompile  = true, .allowedInScript = true, .allowedInBuild = true,
			};


		this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::SET_MODULE_NAME))] = 
			IntrinsicFuncInfo{
				.typeID = create_func_type(
					evo::SmallVector<BaseType::Function::Param>{
						BaseType::Function::Param(
							TypeManager::getTypeStringRef(), BaseType::Function::Param::Kind::READ
						)
					},
					evo::SmallVector<TypeInfo::VoidableID>{TypeInfo::VoidableID::Void()},
					evo::SmallVector<TypeInfo::VoidableID>{},
					true,
					false
				),
				.allowedInComptime = true,  .allowedInRuntime = false,
				.allowedInCompile  = false, .allowedInScript = true, .allowedInBuild = true,
			};


		this->intrinsic_infos[size_t(evo::to_underlying(IntrinsicFunc::Kind::COMPLETE_INIT))] = 
			IntrinsicFuncInfo{
				.typeID = create_func_type(
					evo::SmallVector<BaseType::Function::Param>{},
					evo::SmallVector<TypeInfo::VoidableID>{TypeInfo::VoidableID::Void()},
					evo::SmallVector<TypeInfo::VoidableID>{},
					true,
					true
				),
				.allowedInComptime = true, .allowedInRuntime = true,
				.allowedInCompile  = true, .allowedInScript = true, .allowedInBuild = true,
			};
	
	


		//////////////////////////////////////////////////////////////////////
		// template intrinsic infos

		using TemplateParam = Context::TemplateIntrinsicFuncInfo::TemplateParam;
		using Param = Context::TemplateIntrinsicFuncInfo::Param;
		using Return = Context::TemplateIntrinsicFuncInfo::ReturnParam;


		const auto get_template_intrinsic_info = [&](TemplateIntrinsicFunc::Kind kind) -> TemplateIntrinsicFuncInfo& {
			return this->template_intrinsic_infos[size_t(evo::to_underlying(kind))];
		};


		///////////////////////////////////
		// type traits

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::GET_TYPE_ID) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeTypeID()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::GET_UNDERLYING_TYPE_ID) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeTypeID()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::ARRAY_ELEMENT_TYPE_ID) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeTypeID()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::ARRAY_REF_ELEMENT_TYPE_ID) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeTypeID()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};


		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::NUM_BYTES) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TypeManager::getTypeBool()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeUSize()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::NUM_BITS) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TypeManager::getTypeBool()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeUSize()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::NUM_ALIGN_BYTES) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeUI32()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::NUM_OFFSET_BYTES) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{
				TemplateParam::createType(), TypeManager::getTypeStringRef()
			},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeUSize()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::GET_INTEGER_TYPE_ID) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TypeManager::getTypeUI32(), TypeManager::getTypeBool()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeTypeID()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_DEFAULT_INITIALIZABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_TRIVIALLY_DEFAULT_INITIALIZABLE) =
		TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_COMPTIME_DEFAULT_INITIALIZABLE) =
		TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_RUNTIME_DEFAULT_INITIALIZABLE) =
		TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_NO_ERROR_DEFAULT_INITIALIZABLE) =
		TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_SAFE_DEFAULT_INITIALIZABLE) =
		TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_TRIVIALLY_DELETABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_COMPTIME_DELETABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_RUNTIME_DELETABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_COPYABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_TRIVIALLY_COPYABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_COMPTIME_COPYABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_RUNTIME_COPYABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_NO_ERROR_COPYABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_SAFE_COPYABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_MOVABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_TRIVIALLY_MOVABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_COMPTIME_MOVABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_RUNTIME_MOVABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_NO_ERROR_MOVABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_SAFE_MOVABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_COMPARABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_TRIVIALLY_COMPARABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_COMPTIME_COMPARABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_RUNTIME_COMPARABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_NO_ERROR_COMPARABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_SAFE_COMPARABLE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_INTEGRAL) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_SIGNED_INTEGRAL) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_UNSIGNED_INTEGRAL) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_FLOATING_POINT) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IS_POINTER) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::IMPLEMENTS_INTERFACE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TemplateParam::createType()},
			.params         = evo::SmallVector<Param>(),
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};




		///////////////////////////////////
		// type conversion

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::BIT_CAST) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{1ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::TRUNC) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{1ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::FTRUNC) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{1ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::SEXT) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{1ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::ZEXT) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{1ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::FEXT) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{1ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::I_TO_F) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{1ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::F_TO_I) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{1ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};


		///////////////////////////////////
		// arithmetic

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::ADD) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TypeManager::getTypeBool()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::ADD_WRAP) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul, TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::ADD_SAT) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::FADD) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::SUB) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TypeManager::getTypeBool()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};
		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::SUB_WRAP) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul, TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::SUB_SAT) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::FSUB) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::MUL) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TypeManager::getTypeBool()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::MUL_WRAP) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul, TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::MUL_SAT) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::FMUL) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::DIV) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TypeManager::getTypeBool()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::FDIV) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::REM) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::FNEG) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};


		///////////////////////////////////
		// comparison

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::EQ) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::NEQ) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::LT) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::LTE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::GT) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::GTE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};


		///////////////////////////////////
		// logical

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::AND) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::OR) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::XOR) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 0ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::SHL) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{
				TemplateParam::createType(), TemplateParam::createType(), TypeManager::getTypeBool()
			},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 1ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::SHL_SAT) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType(), TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 1ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::SHR) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{
				TemplateParam::createType(), TemplateParam::createType(), TypeManager::getTypeBool()
			},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::READ, 1ul),
			},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::BIT_REVERSE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::BYTE_SWAP) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::CTPOP) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::CTLZ) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::CTTZ) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};


		///////////////////////////////////
		// atomics

		const BuiltinModule& builtin_module_pthr = this->source_manager[BuiltinModule::ID::PTHR];

		const TypeInfo::ID atomic_ordering_type_id = this->type_manager.getOrCreateTypeInfo(
			TypeInfo(builtin_module_pthr.getSymbol("_AtomicOrdering")->as<BaseType::ID>())
		);

		const TypeInfo::ID atomic_rmw_op_type_id = this->type_manager.getOrCreateTypeInfo(
			TypeInfo(builtin_module_pthr.getSymbol("_AtomicRMWOp")->as<BaseType::ID>())
		);

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::ATOMIC_LOAD) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{
				TemplateParam::createType(), TemplateParam::createType(), atomic_ordering_type_id
			},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{1ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};


		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::ATOMIC_STORE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{
				TemplateParam::createType(), TemplateParam::createType(), atomic_ordering_type_id
			},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul), Param(BaseType::Function::Param::Kind::IN, 1ul)
			},
			.returns        = evo::SmallVector<Return>{TypeInfo::VoidableID::Void()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::CMPXCHG) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{
				TemplateParam::createType(),
				TemplateParam::createType(),
				TypeManager::getTypeBool(),
				atomic_ordering_type_id,
				atomic_ordering_type_id
			},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul),
				Param(BaseType::Function::Param::Kind::READ, 1ul),
				Param(BaseType::Function::Param::Kind::IN, 1ul)
			},
			.returns        = evo::SmallVector<Return>{1ul, TypeManager::getTypeBool()},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::ATOMIC_RMW) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{
				TemplateParam::createType(), TemplateParam::createType(), atomic_rmw_op_type_id, atomic_ordering_type_id
			},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, 0ul),
				Param(BaseType::Function::Param::Kind::IN, 1ul)
			},
			.returns        = evo::SmallVector<Return>{1ul},
			.allowedInComptime = true, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::WASM_MEMORY_GROW) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TypeManager::getTypeUI32()},
			.params         = evo::SmallVector<Param>{
				Param(BaseType::Function::Param::Kind::READ, TypeManager::getTypeUI32())
			},
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeISize()},
			.allowedInComptime = false, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::WASM_MEMORY_SIZE) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TypeManager::getTypeUI32()},
			.params         = evo::SmallVector<Param>{},
			.returns        = evo::SmallVector<Return>{TypeManager::getTypeUSize()},
			.allowedInComptime = false, .allowedInRuntime = true,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};

		get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::MAKE_COMPTIME_BUFFER) = TemplateIntrinsicFuncInfo{
			.templateParams = evo::SmallVector<TemplateParam>{TemplateParam::createType()},
			.params         = evo::SmallVector<Param>{Param(BaseType::Function::Param::Kind::READ, 0ul)},
			.returns        = evo::SmallVector<Return>{0ul},
			.allowedInComptime = true, .allowedInRuntime = false,
			.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
		};


		{
			const TypeInfo::ID panther_warning_type_id = this->type_manager.getOrCreateTypeInfo(
				TypeInfo(builtin_module_pthr.getSymbol("Warning")->as<BaseType::ID>())
			);

			get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::ENABLE_WARNING) = TemplateIntrinsicFuncInfo{
				.templateParams = evo::SmallVector<TemplateParam>{panther_warning_type_id},
				.params         = evo::SmallVector<Param>{},
				.returns        = evo::SmallVector<Return>{TypeInfo::VoidableID::Void()},
				.allowedInComptime = true, .allowedInRuntime = true,
				.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
			};

			get_template_intrinsic_info(TemplateIntrinsicFunc::Kind::DISABLE_WARNING) = TemplateIntrinsicFuncInfo{
				.templateParams = evo::SmallVector<TemplateParam>{panther_warning_type_id},
				.params         = evo::SmallVector<Param>{},
				.returns        = evo::SmallVector<Return>{TypeInfo::VoidableID::Void()},
				.allowedInComptime = true, .allowedInRuntime = true,
				.allowedInCompile  = true, .allowedInScript  = true, .allowedInBuild = true,
			};
		}
	}



	auto Context::getIntrinsicFuncInfo(IntrinsicFunc::Kind kind) const -> const IntrinsicFuncInfo& {
		return this->intrinsic_infos[size_t(evo::to_underlying(kind))];
	}

	auto Context::getTemplateIntrinsicFuncInfo(TemplateIntrinsicFunc::Kind kind) -> TemplateIntrinsicFuncInfo& {
		return this->template_intrinsic_infos[size_t(evo::to_underlying(kind))];
	}




	auto Context::create_builtin_interface_method(
		BuiltinModule::ID builtin_module_id,
		std::string_view name,
		evo::SmallVector<BaseType::Function::Param>&& type_params,
		evo::SmallVector<TypeInfo::VoidableID>&& ret_params,
		evo::SmallVector<sema::Func::Param>&& sema_params,
		bool is_comptime,
		bool is_runtime
	) -> sema::Func::ID {
		evo::debugAssert(type_params.size() == sema_params.size(), "Params must be the same size");

		#if defined(PCIT_CONFIG_DEBUG)
			for(const BaseType::Function::Param& type_param : type_params){
				evo::debugAssert(
					type_param.kind != BaseType::Function::Param::Kind::IN,
					"This function wasn't setup for `in` parameters"
						" - need to be able to set it in `SemaBuffer::createFunc()`"
				);
			}
		#endif


		const uint32_t min_num_params = uint32_t(type_params.size());

		const BaseType::ID created_func_type_id = this->type_manager.getOrCreateFunction(
			BaseType::Function(
				std::move(type_params),
				std::move(ret_params),
				evo::SmallVector<TypeInfo::VoidableID>(),
				BaseType::Function::Attributes{
					.isComptime        = is_comptime,
					.isRuntime         = is_runtime,
					.isUnsafe          = false,
					.isNoReturn        = false,
					.callingConvention = pir::CallingConvention::DEFAULT,
					.abi               = BaseType::Function::ABI::PANTHER,
				},
				true,
				false
			)
		);

		BuiltinModule& builtin_module = this->source_manager[builtin_module_id];

		const sema::Func::ID created_func_id = this->sema_buffer.createFunc(
			builtin_module_id,
			builtin_module.createString(std::string(name)),
			std::string(),
			std::nullopt,
			created_func_type_id.funcID(),
			std::move(sema_params),
			evo::SmallVector<Token::ID>(),
			evo::SmallVector<Token::ID>(),
			std::nullopt,
			min_num_params,
			false,
			sema::Func::Attributes{
				.isPrivate  = false,
				.isRTDiff   = false,
				.isExport   = false,
				.isImplicit = false,
				.isNaked    = false,
			}
		);

		this->sema_buffer.getFunc(created_func_id).status = sema::Func::Status::INTERFACE_METHOD_NO_DEFAULT;

		return created_func_id;
	}



	auto Context::create_builtin_struct(
		BuiltinModule::ID builtin_module_id,
		std::string_view name,
		evo::SmallVector<BaseType::Struct::MemberVar>&& members
	) -> BaseType::Struct::ID {
		BuiltinModule& builtin_module = this->source_manager[builtin_module_id];

		auto members_abi =evo::SmallVector<BaseType::Struct::MemberVar*>();
		members_abi.reserve(members.size());

		for(BaseType::Struct::MemberVar& member : members){
			members_abi.emplace_back(&member);
		}

		const BaseType::ID builtin_struct_type = this->type_manager.createStruct(
			BaseType::Struct{
				.sourceID          = builtin_module_id,
				.name              = builtin_module.createString(std::string(name)),
				.parent            = std::nullopt,
				.templateID        = std::nullopt,
				.instantiation     = std::numeric_limits<uint32_t>::max(),
				.memberVars        = std::move(members),
				.memberVarsABI     = std::move(members_abi),
				.namespacedMembers = nullptr,
				.scopeLevel        = nullptr,
				.isPrivate         = false,
				.isOrdered         = true,
				.isPacked          = false,
			}
		);


		builtin_module.createSymbol(name, builtin_struct_type);

		// these must happen after construction due to how struct type is created
		BaseType::Struct& created_struct = this->type_manager.getStruct(builtin_struct_type.structID());
		created_struct.defCompleted = true;
		created_struct.mayDesignatedInitNew = true;


		return builtin_struct_type.structID();		
	}


	auto Context::create_builtin_enum(
		BuiltinModule::ID builtin_module_id,
		std::string_view name,
		evo::SmallVector<BaseType::Enum::Enumerator>&& enumerators
	) -> BaseType::Enum::ID {
		BuiltinModule& builtin_module = this->source_manager[builtin_module_id];

		const BaseType::ID created_enum = this->type_manager.createEnum(
			BaseType::Enum{
				.sourceID          = builtin_module_id,
				.name              = builtin_module.createString(std::string(name)),
				.parent            = std::nullopt,
				.enumerators       = std::move(enumerators),
				.underlyingTypeID  =
					this->type_manager.getOrCreatePrimitiveBaseType(Token::Kind::TYPE_UI_N, 32).primitiveID(),
				.namespacedMembers = nullptr,
				.scopeLevel        = nullptr,
				.isPrivate         = false,
				.defCompleted      = true,
			}
		);

		builtin_module.createSymbol(name, created_enum);

		return created_enum.enumID();
	}


	auto Context::create_builtin_def_var(
		BuiltinModule::ID builtin_module_id,
		std::string_view name,
		TypeInfo::ID type_id,
		sema::Expr value
	) -> void {
		BuiltinModule& builtin_module = this->source_manager[builtin_module_id];

		const sema::GlobalVar::ID created_global_var = this->sema_buffer.createGlobalVar(
			AST::VarDef::Kind::DEF,
			builtin_module_id,
			builtin_module.createString(std::string(name)),
			std::string(),
			std::nullopt,
			value,
			type_id,
			false,
			false,
			std::nullopt,
			true
		);

		builtin_module.createSymbol(name, created_global_var);
	}


	
}
