# Target-related function and macro definitions for RPCEmu.

function(rpcemu_add_common_includes TARGET)
	target_include_directories(${TARGET} PRIVATE . cpu filesystem interop media networking platform podules presentation presentation/configuration presentation/dialogs presentation/widgets)
endfunction()

# Add an executable.	
macro(rpcemu_add_executables)
	if (NOT DISABLE_INTERPRETER)
		qt_add_executable(rpcemu-interpreter
			${EMBEDDED_RESOURCES}
			${CORE_HEADERS} 
			${CORE_SOURCES} 
			${DIALOG_HEADERS}
			${DIALOG_SOURCES}
			${INTEROP_HEADERS}
			${INTEROP_SOURCES}
			${INTERPRETER_HEADERS} 
			${INTERPRETER_SOURCES} 
			${MEDIA_HEADERS}
			${MEDIA_SOURCES}
			${PLATFORM_FILESYSTEM_HEADERS}
			${PLATFORM_FILESYSTEM_SOURCES}
			${PLATFORM_HEADERS} 
			${PLATFORM_SOURCES}
			${PODULE_HEADERS}
			${PODULE_SOURCES}
			${PRESENTATION_HEADERS}
			${PRESENTATION_SOURCES}
		)
		
		target_compile_definitions(rpcemu-interpreter PUBLIC RPCEMU_CPU_INTERPRETER)
	endif()
	
	if (NOT DISABLE_RECOMPILER)
		qt_add_executable(rpcemu-recompiler
			${EMBEDDED_RESOURCES}
			${CORE_HEADERS} 
			${CORE_SOURCES}
			${DIALOG_HEADERS}
			${DIALOG_SOURCES}
			${INTEROP_HEADERS}
			${INTEROP_SOURCES}
			${MEDIA_HEADERS}
			${MEDIA_SOURCES}
			${PLATFORM_FILESYSTEM_HEADERS}
			${PLATFORM_FILESYSTEM_SOURCES}
			${PLATFORM_RECOMPILER_HEADERS}
			${PLATFORM_RECOMPILER_SOURCES}
			${PLATFORM_HEADERS} 
			${PLATFORM_SOURCES}
			${PODULE_HEADERS}
			${PODULE_SOURCES}
			${PRESENTATION_HEADERS}
			${PRESENTATION_SOURCES}
			${RECOMPILER_HEADERS}
			${RECOMPILER_SOURCES}
		)
		
		if (PLATFORM_BITS EQUAL 32)
			target_compile_definitions(rpcemu-recompiler PUBLIC RPCEMU_CPU_DYNAREC_X86)
		elseif (PLATFORM_BITS EQUAL 64)
			target_compile_definitions(rpcemu-recompiler PUBLIC RPCEMU_CPU_DYNAREC_AMD64)
		endif()
	endif()
endmacro(rpcemu_add_executables)

# Add QT6 libraries to a target.
function(rpcemu_target_add_qt TARGET)
	target_link_libraries(${TARGET} PRIVATE Qt6::Core Qt6::Gui Qt6::Multimedia Qt6::Widgets)
endfunction()
