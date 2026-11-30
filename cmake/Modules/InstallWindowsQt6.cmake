#------------------------------------------------------------------------------
# InstallWindowsQt6.cmake
#------------------------------------------------------------------------------
# This library is free software; you can redistribute it and/or
# modify it under the terms of the GNU Lesser General Public
# License as published by the Free Software Foundation; either
# version 2.1 of the License, or (at your option) any later version.
#
# This library is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
# Lesser General Public License for more details.
#
# You should have received a copy of the GNU Lesser General Public
# License along with this library; if not, write to the Free Software
# Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
# 02110-1301  USA
#------------------------------------------------------------------------------
# Copyright (C) 2026 "Zalewa" <zalewapl@gmail.com>
#------------------------------------------------------------------------------
find_package(Qt6 REQUIRED COMPONENTS Core CoreTools)
if(Qt6_VERSION VERSION_LESS "6.7")
	message(FATAL_ERROR "Windows Qt 6 deployment requires Qt 6.7 or later for DEPLOY_TOOL_OPTIONS.")
endif()

function(doomseeker_install_windows_qt6)
	get_filename_component(compiler_bin_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
	get_property(engine_targets GLOBAL PROPERTY DOOMSEEKER_WINDOWS_QT6_ENGINE_TARGETS)
	foreach(engine_target IN LISTS engine_targets)
		list(APPEND engine_files "engines/$<TARGET_FILE_NAME:${engine_target}>")
	endforeach()

	set(configured_script "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/DeployWindowsQt6.cmake")
	configure_file("${CMAKE_CURRENT_LIST_DIR}/DeployWindowsQt6.cmake.in"
		"${configured_script}" @ONLY)
	file(READ "${configured_script}" deploy_content)

	qt6_generate_deploy_script(TARGET doomseeker OUTPUT_SCRIPT deploy_script
		CONTENT "${deploy_content}")
	install(SCRIPT "${deploy_script}" COMPONENT doomseeker)
endfunction()
doomseeker_install_windows_qt6()
