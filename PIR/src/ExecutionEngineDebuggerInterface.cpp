////////////////////////////////////////////////////////////////////////////////////
//                                                                                //
// Part of PCIT-CPP, under the Apache License v2.0 with LLVM and PCIT exceptions. //
// You may not use this file except in compliance with the License.               //
// See `https://github.com/PCIT-Project/PCIT-CPP/blob/main/LICENSE`for info.      //
//                                                                                //
////////////////////////////////////////////////////////////////////////////////////


#include "../include/ExecutionEngineDebuggerInterface.hpp"

#include "./ExecutionEngineExecutor.hpp"
#include "../include/ExecutionEngine.hpp"


#if defined(EVO_COMPILER_MSVC)
	#pragma warning(default : 4062)
#endif


namespace pcit::pir{


	auto ExecutionEngineDebuggerInterface::getStackFrames() const
	-> evo::ArrayProxy<ExecutionEngineExecutor::StackFrame> {
		return this->executor.stack_frames;
	}

	auto ExecutionEngineDebuggerInterface::getLastErrorCode() const
	-> std::optional<ExecutionEngineExecutor::FuncRunError::Code> {
		return this->executor.last_error;	
	}


	auto ExecutionEngineDebuggerInterface::continueExecution() const
	-> evo::Expected<core::GenericValue, ExecutionEngineExecutor::FuncRunError::Code> {
		if(this->may_continue_execution() == false){
			return evo::Unexpected(*this->executor.last_error);
		}

		this->executor.last_error.reset();
		return this->executor.run_function_impl();
	}

	auto ExecutionEngineDebuggerInterface::stepExecution() const -> std::optional<core::GenericValue> {
		if(this->may_continue_execution() == false){
			return std::nullopt;
		}

		this->executor.last_error.reset();
		return this->executor.run_step();
	}




	
	auto ExecutionEngineDebuggerInterface::getStackTrace() const -> evo::SmallVector<StackFrame> {
		auto stack_trace = evo::SmallVector<StackFrame>();

		for(const ExecutionEngineExecutor::StackFrame& stack_frame : this->executor.stack_frames){
			const Expr& current_expr = (*stack_frame.current_basic_block)[stack_frame.instruction_index - 1];

			auto location = std::optional<meta::SourceLocation>();
			switch(current_expr.kind()){
				break; case Expr::Kind::CALL:
					location = stack_frame.reader.getCall(current_expr).sourceLocation;

				break; case Expr::Kind::CALL_VOID:
					location = stack_frame.reader.getCallVoid(current_expr).sourceLocation;

				break; case Expr::Kind::CALL_NO_RETURN:
					location = stack_frame.reader.getCallNoReturn(current_expr).sourceLocation;

				break; default: break;
			}

			stack_trace.emplace_back(stack_frame.func_id, location);
		}

		return stack_trace;
	}


	auto ExecutionEngineDebuggerInterface::may_continue_execution() const -> bool {
		return this->executor.last_error.has_value() == false
			|| *this->executor.last_error == ExecutionEngineExecutor::FuncRunError::Code::BREAKPOINT;
	}


}