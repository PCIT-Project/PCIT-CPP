////////////////////////////////////////////////////////////////////////////////////
//                                                                                //
// Part of PCIT-CPP, under the Apache License v2.0 with LLVM and PCIT exceptions. //
// You may not use this file except in compliance with the License.               //
// See `https://github.com/PCIT-Project/PCIT-CPP/blob/main/LICENSE`for info.      //
//                                                                                //
////////////////////////////////////////////////////////////////////////////////////


#include "../../include/sema/conversion.hpp"

#include "../../include/Context.hpp"


namespace pcit::panther::sema{


	auto exprToGenericValue(Expr expr, Context& context) -> core::GenericValue {
		switch(expr.kind()){
			case sema::Expr::Kind::INT_VALUE: {
				return core::GenericValue(context.getSemaBuffer().getIntValue(expr.intValueID()).value);
			} break;

			case sema::Expr::Kind::FLOAT_VALUE: {
				return core::GenericValue(context.getSemaBuffer().getFloatValue(expr.floatValueID()).value);
			} break;

			case sema::Expr::Kind::BOOL_VALUE: {
				return core::GenericValue(context.getSemaBuffer().getBoolValue(expr.boolValueID()).value);
			} break;

			case sema::Expr::Kind::STRING_VALUE: {
				return core::GenericValue::createPtr(
					context.getSemaBuffer().getStringValue(expr.stringValueID()).value.data()
				);
			} break;

			case sema::Expr::Kind::AGGREGATE_VALUE: {
				const sema::AggregateValue& aggregate_value =
					context.getSemaBuffer().getAggregateValue(expr.aggregateValueID());

				const size_t output_size = context.getTypeManager().numBytes(aggregate_value.typeID);
				core::GenericValue output = core::GenericValue::createZeroinit(output_size);

				if(aggregate_value.typeID.kind() == BaseType::Kind::STRUCT){
					const BaseType::Struct& struct_type = 
						context.getTypeManager().getStruct(aggregate_value.typeID.structID());

					size_t offset = 0;

					for(size_t i = 0; const BaseType::Struct::MemberVar* member : struct_type.memberVarsABI){
						const core::GenericValue member_val = exprToGenericValue(aggregate_value.values[i], context);

						const size_t member_size = context.getTypeManager().numBytes(member->typeID);

						std::memcpy(&output.writableDataRange()[offset], member_val.dataRange().data(), member_size);

						offset += member_size;

						i += 1;
					}

				}else if(aggregate_value.typeID.kind() == BaseType::Kind::ARRAY){
					const BaseType::Array& array_type = 
						context.getTypeManager().getArray(aggregate_value.typeID.arrayID());

					const size_t elem_size = context.getTypeManager().numBytes(array_type.elementTypeID);

					const size_t num_elems = output_size / elem_size;
					for(size_t i = 0; i < num_elems; i+=1){
						const core::GenericValue elem_val = exprToGenericValue(aggregate_value.values[i], context);

						std::memcpy(&output.writableDataRange()[i * elem_size], elem_val.dataRange().data(), elem_size);
					}

				}else{
					evo::debugAssert(aggregate_value.typeID.kind() == BaseType::Kind::UNION, "Unknown aggregate type");

					const size_t num_elems = context.getTypeManager().numBytes(aggregate_value.typeID);
					for(size_t i = 0; i < num_elems; i+=1){
						const core::GenericValue elem_val = exprToGenericValue(aggregate_value.values[i], context);

						output.writableDataRange()[i] = *elem_val.dataRange().data();
					}
				}

				return output;
			} break;

			case sema::Expr::Kind::CHAR_VALUE: {
				return core::GenericValue(context.getSemaBuffer().getCharValue(expr.charValueID()).value);
			} break;

			case sema::Expr::Kind::RAW_PTR_VALUE: {
				return core::GenericValue(context.getSemaBuffer().getRawPtrValue(expr.rawPtrValueID()).value);
			} break;

			case sema::Expr::Kind::CONVERSION_TO_OPTIONAL: {
				const sema::ConversionToOptional& conversion_to_optional =
					context.getSemaBuffer().getConversionToOptional(expr.conversionToOptionalID());

				const TypeInfo::ID element_type_id = conversion_to_optional.targetTypeID;

				const TypeInfo::ID optional_type_id = context.getTypeManager().getOrCreateTypeInfo(
					context.getTypeManager().getTypeInfo(element_type_id).copyWithPushedQualifier(
						TypeInfo::Qualifier::createOptional()
					)
				);

				const size_t element_type_size = context.getTypeManager().numBytes(element_type_id);
				const size_t optional_type_size = context.getTypeManager().numBytes(optional_type_id);

				const core::GenericValue data_value = exprToGenericValue(conversion_to_optional.expr, context);
				if(optional_type_size == element_type_size){
					return data_value;
				}

				core::GenericValue output = core::GenericValue::createZeroinit(optional_type_size);
				std::memcpy(output.writableDataRange().data(), data_value.dataRange().data(), element_type_size);
				output.writableDataRange()[element_type_size] = std::byte(1);

				return output;
			} break;

			case sema::Expr::Kind::GLOBAL_VAR: {
				const sema::GlobalVar& global_var = context.getSemaBuffer().getGlobalVar(expr.globalVarID());
				return exprToGenericValue(global_var.value.as<sema::Expr>(), context);
			} break;

			case sema::Expr::Kind::DEFAULT_NEW: {
				const sema::DefaultNew& default_new_expr =
					context.getSemaBuffer().getDefaultNew(expr.defaultNewID());

				const size_t num_bytes = context.getTypeManager().numBytes(default_new_expr.targetTypeID);

				return core::GenericValue::createZeroinit(num_bytes);
			} break;

			case sema::Expr::Kind::INIT_ARRAY_REF: {
				const sema::InitArrayRef& init_array_ref_expr =
					context.getSemaBuffer().getInitArrayRef(expr.initArrayRefID());

				const size_t array_size = size_t(init_array_ref_expr.dimensions[0].as<uint64_t>());


				const size_t target_type_size = context.getTypeManager().numBytes(
					BaseType::ID(init_array_ref_expr.targetTypeID)
				);
				core::GenericValue output = core::GenericValue::createZeroinit(target_type_size);


				const void* ptr = [&]() -> const void* {
					switch(init_array_ref_expr.expr.kind()){
						case sema::Expr::Kind::STRING_VALUE: {
							auto sema_to_pir = SemaToPIR(context, context.pir_module, context.sema_to_pir_data);
							const pir::GlobalVar::ID global_string =
								sema_to_pir.createGlobalString(init_array_ref_expr.expr);

							const core::GenericValue& generic_value =
								context.execution_engine.getOrLowerGlobalVarValue(global_string);

							return generic_value.dataRange().data();
						} break;

						case sema::Expr::Kind::ADDR_OF: {
							const sema::Expr addr_of =
								context.getSemaBuffer().getAddrOf(init_array_ref_expr.expr.addrOfID());

							switch(addr_of.kind()){
								case sema::Expr::Kind::AGGREGATE_VALUE: {
									std::optional<pir::GlobalVar::ID> global_buffer =
										context.sema_to_pir_data.lookupComptimeBuffer(addr_of);

									if(global_buffer.has_value() == false){
										const TypeInfo::ID aggregate_type_id =
											context.getTypeManager().getOrCreateTypeInfo(
												TypeInfo(
													context.getSemaBuffer().getAggregateValue(
														addr_of.aggregateValueID()
													).typeID
												)
											);

										auto sema_to_pir =
											SemaToPIR(context, context.pir_module, context.sema_to_pir_data);
										global_buffer = sema_to_pir.createGlobalBuffer(addr_of, aggregate_type_id);
									}

									const core::GenericValue& generic_value =
										context.execution_engine.getOrLowerGlobalVarValue(*global_buffer);

									return generic_value.dataRange().data();
								} break;

								case sema::Expr::Kind::STRING_VALUE: {
									auto sema_to_pir = SemaToPIR(context, context.pir_module, context.sema_to_pir_data);
									const pir::GlobalVar::ID global_string = sema_to_pir.createGlobalString(addr_of);

									const core::GenericValue& generic_value =
										context.execution_engine.getOrLowerGlobalVarValue(global_string);

									return generic_value.dataRange().data();
								} break;

								case sema::Expr::Kind::GLOBAL_VAR: {
									const sema::GlobalVar& global_var =
										context.getSemaBuffer().getGlobalVar(addr_of.globalVarID());

									const core::GenericValue& generic_value =
										context.execution_engine.getOrLowerGlobalVarValue(
											*global_var.comptimePIRGlobal
										);

									return generic_value.dataRange().data();
								} break;

								default: {
									evo::debugFatalBreak("Unknown data target for comptime array ref");
								} break;
							}
						} break;

						default: evo::debugFatalBreak("Invalid init array ref target");
					}
				}();


				const size_t target_ptr_width = context.getTypeManager().numBitsOfPtr();
				if(target_ptr_width == 64){
					*std::bit_cast<const char**>(&output.writableDataRange()[0]) = static_cast<const char*>(ptr);
					*std::bit_cast<uint64_t*>(&output.writableDataRange()[8]) = array_size;

				}else{
					evo::debugAssert(target_ptr_width == 32);

					const uint32_t data_ptr_key = context.execution_engine.getPtrMap().getOrCreateKey(
						std::bit_cast<void*>(ptr)
					);

					*std::bit_cast<uint32_t*>(&output.writableDataRange()[0]) = data_ptr_key;
					*std::bit_cast<uint32_t*>(&output.writableDataRange()[4]) = uint32_t(array_size);
				}

				return output;
			} break;

			default: evo::debugFatalBreak("Invalid comptime value");
		}
	}


	auto extractStringIDFromExpr(Expr expr, const Context& context) -> StringValueID {
		switch(expr.kind()){
			case sema::Expr::Kind::STRING_VALUE: {
				return expr.stringValueID();
			} break;

			case sema::Expr::Kind::INIT_ARRAY_REF: {
				const sema::InitArrayRef& init_array_ref = 
					context.getSemaBuffer().getInitArrayRef(expr.initArrayRefID());

				return extractStringIDFromExpr(init_array_ref.expr, context);
			} break;

			case sema::Expr::Kind::GLOBAL_VAR: {
				const sema::GlobalVar& global_var = context.getSemaBuffer().getGlobalVar(expr.globalVarID());

				return extractStringIDFromExpr(global_var.value.as<sema::Expr>(), context);
			} break;

			default: {
				evo::debugFatalBreak("Not a string value");
			} break;
		}
	}

	auto extractStringFromExpr(Expr expr, const Context& context) -> std::string_view {
		return context.getSemaBuffer().getStringValue(extractStringIDFromExpr(expr, context)).value;
	}


}