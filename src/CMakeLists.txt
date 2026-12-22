cmake_minimum_required(VERSION 3.31)

# Add external macros.
include(cmake/platform.cmake)
include(cmake/target.cmake)

# Determine the languages needed.
rpcemu_detect_languages()

project(rpcemu VERSION 0.9.5 LANGUAGES ${REQUIRED_LANGUAGES})

# Ensure that QT6 is available.
# rpcemu_qt_locate()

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
set(COMMON_HEADERS
	arm-common.h
	cdrom-iso.h
	cmos.h
	cp15.h
	disc-adf.h
	disc-hfe.h
	disc-mfm-common.h
	disc.h
	enum-operators.h
	fdc.h
	i8042.h
	ide.h
	iomd.h
	keyboard.h
	mem.h
	models.h
	podulerom.h
	podules.h
	romload.h
	rpcemu.h
	sound.h
	superio.h
	vidc20.h
	platform/platform-common.h
	qt6/about-dialog.h
	qt6/configure-dialog.h
	qt6/file-dialog.h
	qt6/folder-edit.h
	qt6/main-display.h
	qt6/main-window.h
	qt6/open-file-dialog.h
	qt6/paths.h
	qt6/plt-sound.h
	qt6/rpc-qt6.h
	qt6/save-file-dialog.h
)

# Set source files common to all builds.
set(COMMON_SOURCES 
	arm-common.cpp
	cdrom-iso.cpp
	cmos.cpp
	cp15.cpp
	disc.cpp
	disc-adf.cpp
	disc-hfe.cpp
	disc-mfm-common.cpp
	fdc.cpp
	fpa.cpp
	i8042.cpp
	ide.cpp
	iomd.cpp
	keyboard.cpp
	mem.cpp
	models.cpp
	podulerom.cpp
	podules.cpp
	romload.cpp
	rpcemu.cpp
	sound.cpp
	superio.cpp
	vidc20.cpp
	qt6/about-dialog.cpp
	qt6/configure-dialog.cpp
	qt6/file-dialog.cpp
	qt6/folder-edit.cpp
	qt6/main-display.cpp
	qt6/main-window.cpp
	qt6/open-file-dialog.cpp
	qt6/paths.cpp
	qt6/plt-sound.cpp
	qt6/rpc-qt6.cpp
	qt6/save-file-dialog.cpp
	qt6/settings.cpp
)

# Set embedded resources.
set(EMBEDDED_RESOURCES
	qt6/icon.qrc
	qt6/resources.qrc
)

# Set an empty variable for filesystem headers.
set(FILESYSTEM_HEADERS
)

# Set an empty variable for filesystem sources.
set(FILESYSTEM_SOURCES
)

# Set common headers for HostFS.
set(HOSTFS_HEADERS
	filesystem/hostfs-standard.h
)

# Set common sources for HostFS.
set(HOSTFS_SOURCES
	filesystem/hostfs-standard.cpp
)

# Set interpreter-specific header files.
set(INTERPRETER_HEADERS
	arm.h
)

# Set interpreter-specific source files.
set(INTERPRETER_SOURCES
	arm.cpp
	codegen-null.cpp
)

# Set Linux-specific header files for standard HostFS.
set(LINUX_HOSTFS_HEADERS
	platform/linux/hostfs-linux.h
)

# Set Linux-specific source files for standard HostFS.
set(LINUX_HOSTFS_SOURCES
	platform/linux/hostfs-linux.cpp
)

# Set Linux-specific header files for multiple-drive HostFS.
set(LINUX_MULTI_HOSTFS_HEADERS
	platform/linux/hostfs-multi-linux.h
)

# Set Linux-specific source files for multiple-drive HostFS.
set(LINUX_MULTI_HOSTFS_SOURCES
	platform/linux/hostfs-multi-linux.cpp
)

# Set Linux sources for networking.
set(LINUX_NETWORK_SOURCES
	platform/linux/network-linux.cpp
)

# Set 32-bit recompiler headers for Linux.
set(LINUX_RECOMPILER_HEADERS_32
	arm-common.h
	arm-dynarec.h
	codegen-x86.h
	codegen-x86-common.h
)

# Set 32-bit recompiler sources for Linux.
set(LINUX_RECOMPILER_SOURCES_32
	arm-common.cpp
	arm-dynarec.cpp
	codegen-x86.cpp
)

# Set 64-bit recompiler headers for Linux.
set(LINUX_RECOMPILER_HEADERS_64
	arm-common.h
	arm-dynarec.h
	codegen-amd64.h
	codegen-x86-common.h
)

# Set 64-bit recompiler sources for Linux.
set(LINUX_RECOMPILER_SOURCES_64
	arm-common.cpp
	arm-dynarec.cpp
	codegen-amd64.cpp
)

# Set Linux-specific source files.
set(LINUX_SOURCES
	platform/linux/cdrom-linuxioctl.cpp
	platform/linux/keyboard-linux.cpp
	platform/linux/platform-linux.cpp
)

# Set macOS-specific header files for standard HostFS.
set(MACOS_HOSTFS_HEADERS
	platform/macosx/hostfs-macosx.h
)

# Set macOS-specific source files for standard HostFS.
set(MACOS_HOSTFS_SOURCES
	platform/macosx/hostfs-macosx.cpp
)

# Set macOS-specific header files for multiple-drive HostFS.
set(MACOS_MULTI_HOSTFS_HEADERS
	platform/macosx/hostfs-multi-macosx.h
)

# Set macOS-specific source files for multiple-drive HostFS.
set(MACOS_MULTI_HOSTFS_SOURCES
	platform/macosx/hostfs-multi-macosx.cpp
)

# Set macOS-specific header files.
set(MACOS_HEADERS
	platform/macosx/events-macosx.h
	platform/macosx/hid-macosx.h
	platform/macosx/keyboard-macosx.h
	platform/macosx/platform-macosx.h
	platform/macosx/preferences-macosx.h
	qt6/choose-dialog.h
)

# Set macOS-specific source files.
set(MACOS_SOURCES
	platform/macosx/events-macosx.mm
	platform/macosx/hid-macosx.mm
	platform/macosx/platform-macosx.cpp
	platform/macosx/preferences-macosx.mm
	platform/macosx/keyboard-macosx.cpp
	qt6/choose-dialog.cpp
)

# Set macOS sources for networking.
set(MACOS_NETWORK_SOURCES
	platform/macosx/network-macosx.cpp
)

# Set macOS headers for the recompiler.
set(MACOS_RECOMPILER_HEADERS
	arm-common.h
	arm-dynarec.h
	codegen-amd64.h
	codegen-x86-common.h
)

# Set macOS sources for the recompiler.
set(MACOS_RECOMPILER_SOURCES
	arm-common.cpp
	arm-dynarec.cpp
	codegen-amd64.cpp
)

# Set multiple-drive HostFS headers.
set(MULTI_HOSTFS_HEADERS
	filesystem/hostfs-multi.h
	qt6/hostfs-dialog.h
)

# Set multiple-drive HostFS sources.
set(MULTI_HOSTFS_SOURCES
	filesystem/hostfs-multi.cpp
	qt6/hostfs-dialog.cpp
)

# Set common headers for networking.
set(NETWORK_HEADERS
	network.h
	network-nat.h
	network-slirp.h
	qt6/nat-edit-dialog.h
	qt6/nat-list-dialog.h
	qt6/network-dialog.h
)

# Set common sources for networking.
set(NETWORK_SOURCES
	network.cpp
	network-nat.cpp
	qt6/nat-edit-dialog.cpp
	qt6/nat-list-dialog.cpp
	qt6/network-dialog.cpp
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

# Set headers for SLIRP networking.
set(SLIRP_HEADERS
	slirp/bootp.h
	slirp/cutils.h
	slirp/debug.h
	slirp/if.h
	slirp/ip.h
	slirp/ip_icmp.h
	slirp/libslirp.h
	slirp/main.h
	slirp/mbuf.h
	slirp/misc.h
	slirp/sbuf.h
	slirp/slirp.h
	slirp/slirp_config.h
	slirp/socket.h
	slirp/tcp.h
	slirp/tcp_timer.h
	slirp/tcp_var.h
	slirp/tcpip.h
	slirp/tftp.h
	slirp/udp.h
)

# Set sources for SLIRP networking.
set(SLIRP_SOURCES
	slirp/bootp.c
	slirp/cksum.c
	slirp/cutils.c
	slirp/if.c
	slirp/ip_icmp.c
	slirp/ip_input.c
	slirp/ip_output.c
	slirp/mbuf.c
	slirp/misc.c
	slirp/sbuf.c
	slirp/slirp.c
	slirp/socket.c
	slirp/tcp_input.c
	slirp/tcp_output.c
	slirp/tcp_subr.c
	slirp/tcp_timer.c
	slirp/udp.c
)

# Set Windows-specific header files for standard HostFS.
set(WIN32_HOSTFS_HEADERS
	platform/win/hostfs-win.h
)

# Set Windows-specific source files for standard HostFS.
set(WIN32_HOSTFS_SOURCES
	platform/win/hostfs-win.cpp
)

# Set Windows-specific header files for multiple-drive HostFS.
set(WIN32_MULTI_HOSTFS_HEADERS
	platform/win/hostfs-multi-win.h
)

# Set Windows-specific source files for multiple-drive HostFS.
set(WIN32_MULTI_HOSTFS_SOURCES
	platform/win/hostfs-multi-win.cpp
)

# Set Windows-specific sources for networking.
set(WIN32_NETWORK_SOURCES
	platform/win/network-win.cpp
	platform/win/tap-win32.cpp
)

# Set Windows-specific headers for the recompiler.
set(WIN32_RECOMPILER_HEADERS
	arm.h
	arm-dynarec.h
	codegen-x86.h
	codegen-x86-common.h
)

# Set Windows-specific sources for the recompiler.
set(WIN32_RECOMPILER_SOURCES
	arm-common.cpp
	arm-dynarec.cpp
	codegen-x86.cpp
)

# Set Windows-specific sources.
set(WIN32_SOURCES
	platform/win/cdrom-ioctl.cpp
	platform/win/keyboard-win.cpp
	platform/win/platform-win.cpp
)

# For multiple-drive HostFS, add its files to the filesystem sources.
if (ENABLE_MULTI_HOSTFS)
	message(STATUS "Configuring for multiple-drive HostFS")
	
	list(APPEND FILESYSTEM_HEADERS ${MULTI_HOSTFS_HEADERS})
	list(APPEND FILESYSTEM_SOURCES ${MULTI_HOSTFS_SOURCES})
	
	add_compile_definitions(FEATURE_MULTI_HOSTFS)
else()
	message(STATUS "Configuring for standard HostFS")
	
	list(APPEND FILESYSTEM_HEADERS ${HOSTFS_HEADERS})
	list(APPEND FILESYSTEM_SOURCES ${HOSTFS_SOURCES})
endif()

# For networking, add the common and SLIRP network sources and set the required defines.
if (ENABLE_NETWORKING)
	message(STATUS "Configuring network support")
	
	list(APPEND PLATFORM_HEADERS ${NETWORK_HEADERS} ${SLIRP_HEADERS})
	list(APPEND PLATFORM_SOURCES ${NETWORK_SOURCES} ${SLIRP_SOURCES})
	set_source_files_properties(${SLIRP_SOURCES} PROPERTIES COMPILE_FLAGS -Wno-pragma-pack)
	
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
	
	# Set platform-specific sources.
	list(APPEND PLATFORM_HEADERS ${MACOS_HEADERS})
	list(APPEND PLATFORM_SOURCES ${MACOS_SOURCES})
	list(APPEND PLATFORM_RECOMPILER_HEADERS ${MACOS_RECOMPILER_HEADERS})
	list(APPEND PLATFORM_RECOMPILER_SOURCES ${MACOS_RECOMPILER_SOURCES})
	
	# Set the file to use for the bundle icons.
	set(MACOSX_BUNDLE_ICON_FILE platform/macosx/rpcemu.icns)
	
	# Set the bundle icons.
	set(MACOS_BUNDLE_ICONS "platform/macosx/rpcemu.icns")
	set_source_files_properties(${MACOS_BUNDLE_ICONS} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
	
	# Add the PNG icon.
	set(MACOS_APPLICATION_ICON "qt6/rpcemu-icon.png")
	set_source_files_properties(${MACOS_APPLICATION_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
	
	list(APPEND PLATFORM_SOURCES ${MACOS_BUNDLE_ICONS} ${MACOS_APPLICATION_ICON})
	
	# Add the required files for whatever HostFS implementation is being used.
	if (ENABLE_MULTI_HOSTFS)
		# Multiple drive support.
		list(APPEND PLATFORM_FILESYSTEM_HEADERS ${MACOS_MULTI_HOSTFS_HEADERS})
		list(APPEND PLATFORM_FILESYSTEM_SOURCES ${MACOS_MULTI_HOSTFS_SOURCES})
	else()
		# Standard HostFS.
		list(APPEND PLATFORM_FILESYSTEM_HEADERS ${MACOS_HOSTFS_HEADERS})
		list(APPEND PLATFORM_FILESYSTEM_SOURCES ${MACOS_HOSTFS_SOURCES})
	endif()
	
	# If networking is configured, add the platform-specific network sources.
	if (ENABLE_NETWORKING)
		list(APPEND PLATFORM_SOURCES ${MACOS_NETWORK_SOURCES})

		source_group("Header Files/Slirp" FILES ${SLIRP_HEADERS})
                source_group("Source Files/Slirp" FILES ${SLIRP_SOURCES})
	endif()

	# Define the target executables.
	rpcemu_add_executables()

	# Configure the targets.
	if (NOT DISABLE_INTERPRETER)
		rpcemu_configure_macos_target("qt6-interpreter" "RPCEmu-Interpreter" "x86_64;arm64")
	endif()
	
	if (NOT DISABLE_RECOMPILER)
		rpcemu_configure_macos_target("qt6-recompiler" "RPCEmu-Recompiler" x86_64)
	endif()
elseif (LINUX)
	# Set up builds for Linux.
	
	message(STATUS "Configuring RPCEmu ${CMAKE_PROJECT_VERSION} for Linux")
	
	# Set the platform define.
	add_compile_definitions(RPCEMU_PLATFORM_LINUX)
	
	# Set the bits define.
	rpcemu_add_platform_bits()
	
	# Add platform-specific sources.
	list(APPEND PLATFORM_SOURCES ${LINUX_SOURCES})
	
	# Add the required files for whatever HostFS implementation is being used.
	if (ENABLE_MULTI_HOSTFS)
		# Multiple drive support.
		list(APPEND PLATFORM_FILESYSTEM_HEADERS ${LINUX_MULTI_HOSTFS_HEADERS})
		list(APPEND PLATFORM_FILESYSTEM_SOURCES ${LINUX_MULTI_HOSTFS_SOURCES})
	else()
		# Standard HostFS.
		list(APPEND PLATFORM_FILESYSTEM_HEADERS ${LINUX_HOSTFS_HEADERS})
		list(APPEND PLATFORM_FILESYSTEM_SOURCES ${LINUX_HOSTFS_SOURCES})
	endif()

	# If networking is configured, add the platform-specific network sources.
	if (ENABLE_NETWORKING)
		list(APPEND PLATFORM_SOURCES ${LINUX_NETWORK_SOURCES})
	endif()
	
	# Add the relevant recompiler sources for 32-bit or 64-bit.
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
		rpcemu_configure_linux_target("qt6-interpreter" "rpcemu-interpreter")
	endif()
	
	if (NOT DISABLE_RECOMPILER)
		rpcemu_configure_linux_target("qt6-recompiler" "rpcemu-recompiler")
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
	
	# Add platform-specific sources.
	list(APPEND PLATFORM_SOURCES ${WIN32_SOURCES})
	list(APPEND PLATFORM_RECOMPILER_HEADERS ${WIN32_RECOMPILER_HEADERS})
	list(APPEND PLATFORM_RECOMPILER_SOURCES ${WIN32_RECOMPILER_SOURCES})
	
	# Add the required files for whatever HostFS implementation is being used.
	if (ENABLE_MULTI_HOSTFS)
		# Multiple drive support.
		list(APPEND PLATFORM_FILESYSTEM_HEADERS ${WIN32_MULTI_HOSTFS_HEADERS})
		list(APPEND PLATFORM_FILESYSTEM_SOURCES ${WIN32_MULTI_HOSTFS_SOURCES})
	else()
		# Standard HostFS.
		list(APPEND PLATFORM_FILESYSTEM_HEADERS ${WIN32_HOSTFS_HEADERS})
		list(APPEND PLATFORM_FILESYSTEM_SOURCES ${WIN32_HOSTFS_SOURCES})
	endif()
	
	# If networking is configured, add the platform-specific network sources.
	if (ENABLE_NETWORKING)
		list(APPEND PLATFORM_SOURCES ${WIN32_NETWORK_SOURCES})
	endif()
	
	# Define the target executables.
	rpcemu_add_executables()
	
	# Configure the targets.
	if (NOT DISABLE_INTERPRETER)
		rpcemu_configure_win_target("qt6-interpreter" "RPCEmu-Interpreter")
	endif()
	
	if (NOT DISABLE_RECOMPILER)
		rpcemu_configure_win_target("qt6-recompiler" "RPCEmu-Recompiler")
	endif()
endif()
