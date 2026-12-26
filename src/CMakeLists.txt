cmake_minimum_required(VERSION 3.31)

# Add external macros.
include(cmake/platform.cmake)
include(cmake/target.cmake)

# Determine the languages needed.
rpcemu_detect_languages()

project(rpcemu VERSION 0.9.5 LANGUAGES ${REQUIRED_LANGUAGES})

# Configure QT dependencies.
find_package(Qt6 REQUIRED COMPONENTS Core Gui Multimedia Widgets)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Werror=switch -fno-common")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Werror=switch -fno-common")
set(CMAKE_AUTORCC ON)

# Detect whether 32-bit or 64-bit.
rpcemu_detect_platform_bits()

# Configure as a QT project.
qt_standard_project_setup()

# Set headers common to all builds.
set(CORE_HEADERS
	cmos.h
	configuration.h
	cp15.h
	emulator.h
	enum-operators.h
	fdc.h
	i8042.h
	ide.h
	iomd.h
	keyboard.h
	mem.h
	models.h
	paths.h
	plt-sound.h
	romload.h
	rpcemu.h
	settings.h
	sound.h
	superio.h
	version.h
	vidc20.h
	platform/platform-common.h
	platform/platform-file.h
	platform/platform-hostfs.h
)

# Set source files common to all builds.
set(CORE_SOURCES 
	cmos.cpp
	configuration.cpp
	cp15.cpp
	emulator.cpp
	fdc.cpp
	i8042.cpp
	ide.cpp
	iomd.cpp
	keyboard.cpp
	mem.cpp
	models.cpp
	paths.cpp
	plt-sound.cpp
	romload.cpp
	rpcemu.cpp
	settings.cpp
	sound.cpp
	superio.cpp
	vidc20.cpp
)

# Set embedded resources.
set(EMBEDDED_RESOURCES
	presentation/icon.qrc
	presentation/resources.qrc
)

# Set interoperability header files.
set(INTEROP_HEADERS
	interop/hostfs.h
)

# Set interoperability source files.
set(INTEROP_SOURCES
	interop/hostfs.cpp
)

# Set interpreter-specific header files.
set(INTERPRETER_HEADERS
	cpu/arm.h
	cpu/arm-common.h
)

# Set interpreter-specific source files.
set(INTERPRETER_SOURCES
	cpu/arm.cpp
	cpu/arm-common.cpp
	cpu/codegen-null.cpp
)

# Set Linux-specific headers.
set(LINUX_HEADERS
)

# Set Linux-specific header files for HostFS.
set(LINUX_HOSTFS_HEADERS
	platform/linux/hostfs-linux.h
)

# Set Linux-specific source files for HostFS.
set(LINUX_HOSTFS_SOURCES
	platform/linux/hostfs-linux.cpp
)

# Set Linux sources for networking.
set(LINUX_NETWORK_SOURCES
	platform/linux/network-linux.cpp
)

# Set 32-bit recompiler headers for Linux.
set(LINUX_RECOMPILER_HEADERS_32
	cpu/arm-common.h
	cpu/arm-dynarec.h
	cpu/codegen-x86.h
	cpu/codegen-x86-common.h
)

# Set 32-bit recompiler sources for Linux.
set(LINUX_RECOMPILER_SOURCES_32
	cpu/arm-common.cpp
	cpu/arm-dynarec.cpp
	cpu/codegen-x86.cpp
)

# Set 64-bit recompiler headers for Linux.
set(LINUX_RECOMPILER_HEADERS_64
	cpu/arm-common.h
	cpu/arm-dynarec.h
	cpu/codegen-amd64.h
	cpu/codegen-x86-common.h
)

# Set 64-bit recompiler sources for Linux.
set(LINUX_RECOMPILER_SOURCES_64
	cpu/arm-common.cpp
	cpu/arm-dynarec.cpp
	cpu/codegen-amd64.cpp
)

# Set Linux-specific source files.
set(LINUX_SOURCES
	platform/linux/cdrom-linux.cpp
	platform/linux/keyboard-linux.cpp
	platform/linux/platform-linux.cpp
)

# Set macOS-specific header files for HostFS.
set(MACOS_HOSTFS_HEADERS
	platform/macosx/hostfs-macosx.h
)

# Set macOS-specific source files for HostFS.
set(MACOS_HOSTFS_SOURCES
	platform/macosx/hostfs-macosx.cpp
)

# Set macOS-specific header files.
set(MACOS_HEADERS
	platform/macosx/choose-dialog.h
	platform/macosx/events-macosx.h
	platform/macosx/file-macosx.h
	platform/macosx/hid-macosx.h
	platform/macosx/keyboard-macosx.h
	platform/macosx/platform-macosx.h
	platform/macosx/preferences-macosx.h
)

# Set macOS sources for networking.
set(MACOS_NETWORK_SOURCES
	platform/macosx/network-macosx.cpp
)

# Set macOS headers for the recompiler.
set(MACOS_RECOMPILER_HEADERS
	cpu/arm-common.h
	cpu/arm-dynarec.h
	cpu/codegen-amd64.h
	cpu/codegen-x86-common.h
)

# Set macOS sources for the recompiler.
set(MACOS_RECOMPILER_SOURCES
	cpu/arm-common.cpp
	cpu/arm-dynarec.cpp
	cpu/codegen-amd64.cpp
)

# Set macOS-specific source files.
set(MACOS_SOURCES
	platform/macosx/choose-dialog.cpp
	platform/macosx/events-macosx.mm
	platform/macosx/hid-macosx.mm
	platform/macosx/keyboard-macosx.cpp
	platform/macosx/platform-macosx.cpp
	platform/macosx/preferences-macosx.mm
)

# Set media headers.
set(MEDIA_HEADERS
	media/cdrom-ioctl.h
	media/cdrom-iso.h
	media/disc-adf.h
	media/disc-hfe.h
	media/disc-mfm-common.h
	media/disc.h
	media/drive-limits.h
)

# Set media sources.
set(MEDIA_SOURCES
	media/cdrom-iso.cpp
	media/disc-adf.cpp
	media/disc-hfe.cpp
	media/disc-mfm-common.cpp
	media/disc.cpp
)

# Set common headers for networking.
set(NETWORK_HEADERS
	networking/network.h
	networking/network-nat.h
	networking/network-slirp.h
	presentation/dialogs/nat-edit-dialog.h
	presentation/dialogs/nat-list-dialog.h
	presentation/dialogs/network-dialog.h
)

# Set common sources for networking.
set(NETWORK_SOURCES
	networking/network.cpp
	networking/network-nat.cpp
	presentation/dialogs/nat-edit-dialog.cpp
	presentation/dialogs/nat-list-dialog.cpp
	presentation/dialogs/network-dialog.cpp
)

# Set an empty variable for platform-specific filesystem headers.
set(PLATFORM_FILESYSTEM_HEADERS
)

# Set an empty variable for platform-specific filesystem sources.
set(PLATFORM_FILESYSTEM_SOURCES
)

# Set an empty variable for platform-specific recompiler headers.
set(PLATFORM_RECOMPILER_HEADERS
)

# Set an empty variable for platform-specific recompiler sources.
set(PLATFORM_RECOMPILER_SOURCES
)

# Set an empty variable for platform-specific headers.
set(PLATFORM_HEADERS
)

# Set an empty variable for platform-specific sources.
set(PLATFORM_SOURCES
)

# Set headers for podules.
set(PODULE_HEADERS
	podules/podulerom.h
	podules/podules.h
)

# Set sources for podules.
set(PODULE_SOURCES
	podules/podulerom.cpp
	podules/podules.cpp
)

# Set headers for the presentation layer.
set(PRESENTATION_HEADERS
	presentation/main-display.h
	presentation/main-window.h
	presentation/configuration/configure-dialog.h
	presentation/dialogs/about-dialog.h
	presentation/dialogs/file-dialog.h
	presentation/dialogs/hostfs-dialog.h
	presentation/dialogs/open-file-dialog.h
	presentation/dialogs/save-file-dialog.h
	presentation/widgets/folder-edit.h
)

# Set sources for the presentation layer.
set(PRESENTATION_SOURCES
	presentation/main-display.cpp
	presentation/main-window.cpp
	presentation/configuration/configure-dialog.cpp
	presentation/dialogs/about-dialog.cpp
	presentation/dialogs/file-dialog.cpp
	presentation/dialogs/hostfs-dialog.cpp
	presentation/dialogs/open-file-dialog.cpp
	presentation/dialogs/save-file-dialog.cpp
	presentation/widgets/folder-edit.cpp
)

# Set headers for SLIRP networking.
set(SLIRP_HEADERS
	networking/slirp/bootp.h
	networking/slirp/cutils.h
	networking/slirp/debug.h
	networking/slirp/if.h
	networking/slirp/ip.h
	networking/slirp/ip_icmp.h
	networking/slirp/libslirp.h
	networking/slirp/main.h
	networking/slirp/mbuf.h
	networking/slirp/misc.h
	networking/slirp/sbuf.h
	networking/slirp/slirp.h
	networking/slirp/slirp_config.h
	networking/slirp/socket.h
	networking/slirp/tcp.h
	networking/slirp/tcp_timer.h
	networking/slirp/tcp_var.h
	networking/slirp/tcpip.h
	networking/slirp/tftp.h
	networking/slirp/udp.h
)

# Set sources for SLIRP networking.
set(SLIRP_SOURCES
	networking/slirp/bootp.c
	networking/slirp/cksum.c
	networking/slirp/cutils.c
	networking/slirp/if.c
	networking/slirp/ip_icmp.c
	networking/slirp/ip_input.c
	networking/slirp/ip_output.c
	networking/slirp/mbuf.c
	networking/slirp/misc.c
	networking/slirp/sbuf.c
	networking/slirp/slirp.c
	networking/slirp/socket.c
	networking/slirp/tcp_input.c
	networking/slirp/tcp_output.c
	networking/slirp/tcp_subr.c
	networking/slirp/tcp_timer.c
	networking/slirp/udp.c
)

# Set Windows-specific headers.
set(WIN32_HEADERS
	platform/win/file-win.h
)

# Set Windows-specific header files for HostFS.
set(WIN32_HOSTFS_HEADERS
	platform/win/hostfs-win.h
)

# Set Windows-specific source files for HostFS.
set(WIN32_HOSTFS_SOURCES
	platform/win/hostfs-win.cpp
)

# Set Windows-specific sources for networking.
set(WIN32_NETWORK_SOURCES
	platform/win/network-win.cpp
	platform/win/tap-win.cpp
)

# Set Windows-specific headers for the recompiler.
set(WIN32_RECOMPILER_HEADERS
	cpu/arm.h
	cpu/arm-dynarec.h
	cpu/codegen-x86.h
	cpu/codegen-x86-common.h
)

# Set Windows-specific sources for the recompiler.
set(WIN32_RECOMPILER_SOURCES
	cpu/arm-common.cpp
	cpu/arm-dynarec.cpp
	cpu/codegen-x86.cpp
)

# Set Windows-specific sources.
set(WIN32_SOURCES
	platform/win/cdrom-win.cpp
	platform/win/keyboard-win.cpp
	platform/win/platform-win.cpp
)

# For networking, add the common and SLIRP network sources and set the required defines.
if (ENABLE_NETWORKING)
	message(STATUS "Configuring network support")
	
	list(APPEND PLATFORM_HEADERS ${NETWORK_HEADERS} ${SLIRP_HEADERS})
	list(APPEND PLATFORM_SOURCES ${NETWORK_SOURCES} ${SLIRP_SOURCES})
	set_source_files_properties(${SLIRP_SOURCES} PROPERTIES COMPILE_FLAGS "-Wno-pragma-pack -Wno-shorten-64-to-32")
	
	add_compile_definitions(FEATURE_NETWORKING CONFIG_SLIRP)
else()
	message(STATUS "Network support not specified")
endif()

if (APPLE)
	# Set up builds for macOS.
	
	message(STATUS "Configuring RPCEmu ${CMAKE_PROJECT_VERSION} for Apple macOS")
	
	# Set the platform define.
	add_compile_definitions(RPCEMU_PLATFORM_MACOS)
	
	# Set the bits define.
	rpcemu_add_platform_bits()
	
	# Set platform-specific files.
	list(APPEND PLATFORM_HEADERS ${MACOS_HEADERS})
	list(APPEND PLATFORM_SOURCES ${MACOS_SOURCES})
	list(APPEND PLATFORM_RECOMPILER_HEADERS ${MACOS_RECOMPILER_HEADERS})
	list(APPEND PLATFORM_RECOMPILER_SOURCES ${MACOS_RECOMPILER_SOURCES})

	# Add the required files for HostFS.
	list(APPEND PLATFORM_FILESYSTEM_HEADERS ${MACOS_HOSTFS_HEADERS})
	list(APPEND PLATFORM_FILESYSTEM_SOURCES ${MACOS_HOSTFS_SOURCES})

	if (ENABLE_NETWORKING)
		# If networking is configured, add the platform-specific network sources.
		list(APPEND PLATFORM_SOURCES ${MACOS_NETWORK_SOURCES})

		source_group("Header Files/Slirp" FILES ${SLIRP_HEADERS})
                source_group("Source Files/Slirp" FILES ${SLIRP_SOURCES})

		# Define supported networking types.
		add_compile_definitions(FEATURE_NETWORKING_NAT)
	endif()
	
	# Set the file to use for the bundle icons.
	set(MACOSX_BUNDLE_ICON_FILE platform/macosx/rpcemu.icns)
	
	# Set the bundle icons.
	set(MACOS_BUNDLE_ICONS "platform/macosx/rpcemu.icns")
	set_source_files_properties(${MACOS_BUNDLE_ICONS} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
	
	# Add the PNG icon.
	set(MACOS_APPLICATION_ICON "presentation/rpcemu-icon.png")
	set_source_files_properties(${MACOS_APPLICATION_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
	
	list(APPEND PLATFORM_SOURCES ${MACOS_BUNDLE_ICONS} ${MACOS_APPLICATION_ICON})

	# Define the target executables.
	rpcemu_add_executables()

	# Configure the targets.
	if (NOT DISABLE_INTERPRETER)
		rpcemu_configure_macos_target("rpcemu-interpreter" "RPCEmu-Interpreter" "x86_64;arm64")
	endif()
	
	if (NOT DISABLE_RECOMPILER)
		rpcemu_configure_macos_target("rpcemu-recompiler" "RPCEmu-Recompiler" x86_64)
	endif()
elseif (LINUX)
	# Set up builds for Linux.
	
	message(STATUS "Configuring RPCEmu ${CMAKE_PROJECT_VERSION} for Linux")
	
	# Set the platform define.
	add_compile_definitions(RPCEMU_PLATFORM_LINUX)
	
	# Set the bits define.
	rpcemu_add_platform_bits()
	
	# Add platform-specific files.
	list(APPEND PLATFORM_HEADERS ${LINUX_HEADERS})
	list(APPEND PLATFORM_SOURCES ${LINUX_SOURCES})

	# Add the required files for HostFS.
	list(APPEND PLATFORM_FILESYSTEM_HEADERS ${LINUX_HOSTFS_HEADERS})
	list(APPEND PLATFORM_FILESYSTEM_SOURCES ${LINUX_HOSTFS_SOURCES})

	if (ENABLE_NETWORKING)
		# If networking is configured, add the platform-specific network sources.
		list(APPEND PLATFORM_SOURCES ${LINUX_NETWORK_SOURCES})

		# Define supported networking types.
		add_compile_definitions(FEATURE_NETWORKING_BRIDGE)
		add_compile_definitions(FEATURE_NETWORKING_NAT)
		add_compile_definitions(FEATURE_NETWORKING_TUNNELLING)
	endif()
	
	# Add the relevant recompiler files for 32-bit or 64-bit.
	if (PLATFORM_BITS EQUAL 32)
		list(APPEND PLATFORM_RECOMPILER_HEADERS ${LINUX_RECOMPILER_HEADERS_32})
		list(APPEND PLATFORM_RECOMPILER_SOURCES ${LINUX_RECOMPILER_SOURCES_32})
	else()
		list(APPEND PLATFORM_RECOMPILER_HEADERS ${LINUX_RECOMPILER_HEADERS_64})
		list(APPEND PLATFORM_RECOMPILER_SOURCES ${LINUX_RECOMPILER_SOURCES_64})
	endif()

	# Define the target executables.
	rpcemu_add_executables()
	
	# Configure the targets.
	if (NOT DISABLE_INTERPRETER)
		rpcemu_configure_linux_target("rpcemu-interpreter" "rpcemu-interpreter")
	endif()
	
	if (NOT DISABLE_RECOMPILER)
		rpcemu_configure_linux_target("rpcemu-recompiler" "rpcemu-recompiler")
	endif()
elseif (WIN32)
	# Set up builds for Windows.
	
	message(STATUS "Configuring RPCEmu ${CMAKE_PROJECT_VERSION} for Windows")
	
	# Set the platform define.
	add_compile_definitions(RPCEMU_PLATFORM_WIN32)
	
	# Set the bits define.
	rpcemu_add_platform_bits()
	
	# Set the application icon.
	set(APP_ICON_RESOURCE_WINDOWS "win/rpcemu.rc")
	
	# Add platform-specific files.
	list(APPEND PLATFORM_HEADERS ${WIN32_HEADERS})
	list(APPEND PLATFORM_SOURCES ${WIN32_SOURCES})
	list(APPEND PLATFORM_RECOMPILER_HEADERS ${WIN32_RECOMPILER_HEADERS})
	list(APPEND PLATFORM_RECOMPILER_SOURCES ${WIN32_RECOMPILER_SOURCES})

	# Add the required files for HostFS.
	list(APPEND PLATFORM_FILESYSTEM_HEADERS ${WIN32_HOSTFS_HEADERS})
	list(APPEND PLATFORM_FILESYSTEM_SOURCES ${WIN32_HOSTFS_SOURCES})
	
	if (ENABLE_NETWORKING)
		# If networking is configured, add the platform-specific network sources.
		list(APPEND PLATFORM_SOURCES ${WIN32_NETWORK_SOURCES})

		# Define supported networking types.
		add_compile_definitions(FEATURE_NETWORKING_BRIDGE)
		add_compile_definitions(FEATURE_NETWORKING_NAT)
	endif()
	
	# Define the target executables.
	rpcemu_add_executables()
	
	# Configure the targets.
	if (NOT DISABLE_INTERPRETER)
		rpcemu_configure_win_target("rpcemu-interpreter" "RPCEmu-Interpreter")
	endif()
	
	if (NOT DISABLE_RECOMPILER)
		rpcemu_configure_win_target("rpcemu-recompiler" "RPCEmu-Recompiler")
	endif()
endif()
