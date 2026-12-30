/**************************************************************************/
/*  unity_compat.cpp                                                      */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             REDOT ENGINE                               */
/*                        https://redotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2024-present Redot Engine contributors                   */
/*                                          (see REDOT_AUTHORS.md)        */
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "unity_compat.h"

#include "../import/engine_importer.h"
#include "compat_sources.h"

#include "core/io/file_access.h"

namespace UnityCompat {

String make_assembly_name(const String &p_project_name) {
	String name;
	for (int i = 0; i < p_project_name.length(); i++) {
		const char32_t c = p_project_name[i];
		const bool valid = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
		name += valid ? String::chr(c) : String("_");
	}
	if (name.is_empty()) {
		name = "RedotProject";
	}
	if (name[0] >= '0' && name[0] <= '9') {
		name = "_" + name;
	}
	return name;
}

String autoload_script_path() {
	return "res://Scripts/GodotCompatibility/UnityEngineAutoLoad.cs";
}

Error write_sources(const String &p_project_dir, Ref<ProjectImportReport> p_report, const String &p_scripts_folder) {
	const String scripts_root = p_project_dir.path_join(p_scripts_folder);
	Error err = ProjectImportUtils::ensure_dir(scripts_root);
	ERR_FAIL_COND_V(err != OK, err);

	int written = 0;
	for (int i = 0; i < UnityCompatData::kFileCount; i++) {
		const UnityCompatData::SourceFile &file = UnityCompatData::kFiles[i];
		const String destination = scripts_root.path_join(String::utf8(file.path));
		err = ProjectImportUtils::ensure_dir(destination.get_base_dir());
		if (err != OK) {
			continue;
		}
		if (ProjectImportUtils::write_text(destination, String::utf8(file.contents)) == OK) {
			written++;
		}
	}
	ProjectImportUtils::write_text(scripts_root.path_join("UnityEngineCompat.LICENSE"), String::utf8(UnityCompatData::kLicense));
	ProjectImportUtils::write_text(scripts_root.path_join("UnityEngineCompat.md"),
			"# UnityEngine Compatibility Layer\n\n"
			"These C# sources provide a UnityEngine/UnityEngine.UI API layer on top of Redot for scripts\n"
			"converted from Unity by the Redot project converter. They are based on the MIT-licensed\n"
			"unity-godot-compat project (Copyright (c) 2017 Nathan Warden) and adapted for Redot's\n"
			"direct node attachment model. See UnityEngineCompat.LICENSE for the full license text.\n");
	if (p_report.is_valid()) {
		if (written == UnityCompatData::kFileCount) {
			p_report->info(vformat("Folded the UnityEngine compatibility layer (%d C# files) into %s.", written, p_scripts_folder));
		} else {
			p_report->warning(vformat("Only %d of %d UnityEngine compatibility files could be written.", written, UnityCompatData::kFileCount), scripts_root);
		}
	}
	return written == UnityCompatData::kFileCount ? OK : ERR_CANT_CREATE;
}

static String _solution_guid(const String &p_seed) {
	const String md5 = p_seed.md5_text().to_upper();
	return vformat("%s-%s-%s-%s-%s", md5.substr(0, 8), md5.substr(8, 4), md5.substr(12, 4), md5.substr(16, 4), md5.substr(20, 12));
}

static String _csproj_text(const String &p_assembly_name, const String &p_project_name) {
	return vformat(
			"<Project Sdk=\"Redot.NET.Sdk/26.1.0\">\n"
			"  <PropertyGroup>\n"
			"    <TargetFramework>net10.0</TargetFramework>\n"
			"    <EnableDynamicLoading>true</EnableDynamicLoading>\n"
			"    <Nullable>disable</Nullable>\n"
			"    <AllowUnsafeBlocks>true</AllowUnsafeBlocks>\n"
			"    <AssemblyName>%s</AssemblyName>\n"
			"    <RootNamespace>%s</RootNamespace>\n"
			"    <DefineConstants>$(DefineConstants);UNITY_5_3_OR_NEWER;UNITY_2017_1_OR_NEWER;UNITY_2018_1_OR_NEWER;UNITY_2019_1_OR_NEWER;UNITY_2020_1_OR_NEWER;UNITY_2021_1_OR_NEWER;UNITY_2022_1_OR_NEWER;UNITY_2022_2_OR_NEWER;UNITY_2022_3_OR_NEWER;UNITY_2023_1_OR_NEWER;UNITY_STANDALONE;UNITY_STANDALONE_WIN;UNITY_64</DefineConstants>\n"
			"    <NoWarn>$(NoWarn);CS8632;CS0618</NoWarn>\n"
			"  </PropertyGroup>\n"
			"  <ItemGroup>\n"
			"    <!-- Unity source scripts are kept untouched in Assets/ for reference; only converted scripts compile. -->\n"
			"    <Compile Remove=\"Assets/**/*.cs\" />\n"
			"    <Compile Remove=\"Assets/**/*.asmdef\" />\n"
			"  </ItemGroup>\n"
			"</Project>\n",
			p_assembly_name, p_assembly_name);
}

static String _solution_text(const String &p_assembly_name, const String &p_project_dir) {
	const String guid = _solution_guid(p_project_dir);
	return vformat(
			"Microsoft Visual Studio Solution File, Format Version 12.00\n"
			"# Visual Studio Version 17\n"
			"VisualStudioVersion = 17.0.31903.59\n"
			"MinimumVisualStudioVersion = 10.0.40219.1\n"
			"Project(\"{FAE04EC0-301F-11D3-BF4B-00C04F79EFBC}\") = \"%s\", \"%s.csproj\", \"{%s}\"\n"
			"EndProject\n"
			"Global\n"
			"\tGlobalSection(SolutionConfigurationPlatforms) = preSolution\n"
			"\t\tDebug|Any CPU = Debug|Any CPU\n"
			"\t\tExportDebug|Any CPU = ExportDebug|Any CPU\n"
			"\t\tExportRelease|Any CPU = ExportRelease|Any CPU\n"
			"\tEndGlobalSection\n"
			"\tGlobalSection(ProjectConfigurationPlatforms) = postSolution\n"
			"\t\t{%s}.Debug|Any CPU.ActiveCfg = Debug|Any CPU\n"
			"\t\t{%s}.Debug|Any CPU.Build.0 = Debug|Any CPU\n"
			"\t\t{%s}.ExportDebug|Any CPU.ActiveCfg = ExportDebug|Any CPU\n"
			"\t\t{%s}.ExportDebug|Any CPU.Build.0 = ExportDebug|Any CPU\n"
			"\t\t{%s}.ExportRelease|Any CPU.ActiveCfg = ExportRelease|Any CPU\n"
			"\t\t{%s}.ExportRelease|Any CPU.Build.0 = ExportRelease|Any CPU\n"
			"\tEndGlobalSection\n"
			"EndGlobal\n",
			p_assembly_name, p_assembly_name, guid,
			guid, guid, guid, guid, guid, guid);
}

Error write_project_files(const String &p_project_dir, const String &p_assembly_name) {
	const String name = make_assembly_name(p_assembly_name);
	Error err = ProjectImportUtils::write_text(p_project_dir.path_join(name + ".csproj"), _csproj_text(name, p_assembly_name));
	if (err != OK) {
		return err;
	}
	return ProjectImportUtils::write_text(p_project_dir.path_join(name + ".sln"), _solution_text(name, p_project_dir));
}

} // namespace UnityCompat
