if(LINUX)
	# Use the actual SDK ELF objects. Git checkouts without symlink support
	# contain text files for lib*.so and lib*.so.6.
	set_base_outdir()
	foreach(library IN ITEMS menuw formw ncursesw)
		set(runtime "${SDK_DIR}/ncurses/lib/lib${library}.so.6.0")
		add_library(${library} SHARED IMPORTED GLOBAL)
		set_target_properties(${library} PROPERTIES
			INTERFACE_INCLUDE_DIRECTORIES "${SDK_DIR}/ncurses/include"
			IMPORTED_LOCATION "${runtime}")
		deploy_runtime_file("${runtime}" "${base_outdir}/lib${library}.so.6")
		deploy_runtime_file("${runtime}" "${base_outdir}/lib${library}.so")
	endforeach()

	set_target_properties(ncursesw PROPERTIES LINK_INTERFACE_LIBRARIES "menuw;formw")
endif()
