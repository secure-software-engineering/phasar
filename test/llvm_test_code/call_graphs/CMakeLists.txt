set(NoMem2regSources
	function_object_1.cpp
	extern_callback_attribute.c
	extern_callback_attribute_indirect.c
	extern_callback_invalid_metadata_arg.c
	extern_callback_kmpc_fork_call.c
	extern_callback_kmpc_fork_teams.c
	extern_callback_misc.c
	extern_callback_mismatched_callback_arity.c
	extern_callback_non_pointer_callee_arg.c
	extern_callback_pthread.c
	extern_callback_pthread_indirect.c
	extern_callback_pthread_multiple.c
	extern_callback_qsort.c
	extern_callback_scandir.c
	extern_callback_search.c
	extern_callback_too_few_broker_args.c
	function_pointer_1.c
	function_pointer_2.cpp
	function_pointer_3.cpp
	global_initializer_fptr_1.c
	special_member_functions_1.cpp
	static_callsite_10.cpp
	static_callsite_11.cpp
	static_callsite_12.cpp
	static_callsite_13.cpp
	static_callsite_1.c
	static_callsite_2.c
	static_callsite_3.c
	static_callsite_4.cpp
	static_callsite_5.cpp
	static_callsite_6.cpp
	static_callsite_7.cpp
	static_callsite_8.cpp
	static_callsite_9.cpp
	type_graph_1.cpp
	virtual_call_1.cpp
	virtual_call_2.cpp
	virtual_call_3.cpp
	virtual_call_4.cpp
	virtual_call_5.cpp
	virtual_call_6.cpp
	virtual_call_7.cpp
	virtual_call_8.cpp
	virtual_call_9.cpp
	virtual_call_10.cpp
	virtual_call_11.cpp
	global_ctor_dtor_1.cpp
	global_ctor_dtor_2.cpp
	global_ctor_dtor_3.cpp
	global_ctor_dtor_4.cpp
)

foreach(TEST_SRC ${NoMem2regSources})
  generate_ll_file(FILE ${TEST_SRC})
endforeach(TEST_SRC)

foreach(TEST_SRC ${NoMem2regSources})
  generate_ll_file(FILE ${TEST_SRC} DEBUG)
endforeach(TEST_SRC)

# One pointer has typed and erased debug users in distinct inline contexts.
generate_ll_file(FILE virtual_receiver_context_o2.cpp O2 DEBUG)

set(OptimizedSources
	optimized_ops_table_1.c
	optimized_virtual_call_1.cpp
)

foreach(TEST_SRC ${OptimizedSources})
  generate_ll_file(FILE ${TEST_SRC} O2)
  generate_ll_file(FILE ${TEST_SRC} O2 DEBUG)
endforeach(TEST_SRC)
