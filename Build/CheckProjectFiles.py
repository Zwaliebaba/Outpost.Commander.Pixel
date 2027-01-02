#!/usr/bin/env python3
"""The rules clang-tidy cannot see (AGENTS.md §1 to §3): project registration, build settings, file and type names, spelling."""
import hashlib
import re
import sys
import uuid
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MSBUILD = "{http://schemas.microsoft.com/developer/msbuild/2003}"
SUBDIRECTORIES = {"Shader", "CompiledShader"}
# Only the executable has these: what goes into its package, and never source.
ASSET_DIRECTORIES = {"OutpostCommander": {("Assets",), ("Assets", "Audio"), ("Assets", "Texts"), ("Assets", "Textures")}}
SOURCE_SUFFIXES = {".cpp", ".h", ".hlsl", ".rc"}
BANNED_SUFFIXES = {".hpp", ".cc", ".cxx", ".inl"}
BANNED_FILTERS = {"Source Files", "Header Files", "Resource Files"}
FREE_NAMES = {"pch.h", "pch.cpp", "framework.h", "targetver.h", "Resource.h"}

# What may differ between Debug and Release (AGENTS.md §3). PreprocessorDefinitions is compared after _DEBUG and NDEBUG are dropped.
MAY_DIFFER = {
    "Optimization", "FunctionLevelLinking", "IntrinsicFunctions", "UseDebugLibraries", "RuntimeLibrary", "LinkIncremental",
    "WholeProgramOptimization", "EnableCOMDATFolding", "OptimizeReferences",
}
REQUIRED = {
    "PlatformToolset": "v145", "CharacterSet": "Unicode", "LanguageStandard": "stdcpplatest", "ConformanceMode": "true",
    "WarningLevel": "Level4", "TreatWarningAsError": "true", "FloatingPointModel": "Precise",
}
# The platforms, and the one setting that differs between them (AGENTS.md R16).
INSTRUCTION_SETS = {"x64": "AdvancedVectorExtensions2", "ARM64": "CPUExtensionRequirementsARMv87"}
CONFIGURATIONS = {f"{configuration}|{platform}" for configuration in ("Debug", "Release") for platform in INSTRUCTION_SETS}
CONDITION = re.compile(r"'(\$\([^']*)'\s*==\s*'([^']*)'")
# Who may build on whom (ADR-004). The client side and the server side meet only in the game, which still has a server inside. The tests of a library may use that library and what it may build on.
LIBRARIES = {
    "NeuronCore": set(),
    "NeuronServer": {"NeuronCore"},
    "NeuronClient": {"NeuronCore"},
    "GameCommon": {"NeuronCore"},
    "GameLogic": {"NeuronCore", "NeuronServer", "GameCommon"},
    "GameApp": {"NeuronCore", "NeuronClient", "GameCommon"},
}
# The server program has no test library, and nothing of the client (ADR-028).
PROGRAMS = {"OutpostServer": {"NeuronCore", "NeuronServer", "GameCommon", "GameLogic"}}
SPELLINGS = re.compile(
    r"colour|behaviour|neighbour|flavour|harbour|centre(?!d)|grey|cancelled|"
    r"(?:initial|serial|normal|quant|synchron|optim)is(?:e|ing|ation)", re.IGNORECASE)
# Names of the Windows SDK keep its spelling, also where it does not follow its own (R4).
SDK_NAMES = {"ERROR_CANCELLED", "NTE_USER_CANCELLED"}
TYPE = re.compile(r"\b(?:class|struct|enum(?:\s+class)?|concept|union)\s+([A-Za-z_]\w*)\s*(?:final\s*)?[:{=]|\busing\s+([A-Za-z_]\w*)\s*=")
BAD_TYPE = re.compile(r"^[CSEI][A-Z][a-z]|(?:Base|Abstract|Impl|_t)$")
# The namespaces a .cpp opens once it names them more often than this (AGENTS.md R10). Never std.
MAX_QUALIFIED = 4
NAMESPACES = ["Neuron", "Game", "DirectX", "winrt", *(f"{library}Tests" for library in LIBRARIES)]
# The one place for a plain new, a trace to the debugger and a check (ADR-026), and what stands in the code instead.
DEBUG_FILES = {"Debug.h", "Debug.cpp"}
INSTEAD = {
    r"(?<!operator )\bnew\b": "NEW", r"\bOutputDebugString[AW]?\b": "DebugTrace", r"\b(?:assert|_ASSERTE?)\s*\(": "ASSERT",
    r"\b(?:__debugbreak|DebugBreak)\b": "Fatal",
}
COMMENT_OR_STRING = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"', re.DOTALL)

problems: list[str] = []


def local(node: ET.Element) -> str:
    return node.tag.removeprefix(MSBUILD)


def registered(path: Path) -> dict[str, str]:
    """Every file an .vcxproj or .filters names, with its filter."""
    files = {}
    for group in ET.parse(path).getroot().iter(MSBUILD + "ItemGroup"):
        for item in group:
            if "Include" in item.attrib and local(item) not in ("ProjectConfiguration", "ProjectReference", "ProjectCapability", "Filter"):
                name = item.attrib["Include"]
                if name in files:
                    problems.append(f"{path.name}: {name} is listed twice.")
                files[name] = (item.findtext(MSBUILD + "Filter") or "").strip()
    return files


def applies(node: ET.Element, configuration: str, platform: str) -> bool:
    """Whether the Condition of this node holds. One that is not about configuration or platform does not count."""
    condition = node.attrib.get("Condition", "")
    if not condition:
        return True
    match = CONDITION.fullmatch(condition)
    return match is not None and match.group(1).replace("$(Configuration)", configuration).replace("$(Platform)", platform) == match.group(2)


def settings(path: Path, configuration: str, platform: str = "x64") -> dict[str, str]:
    """The settings of one configuration, flattened to 'Group/Name'."""
    found = {}
    for group in ET.parse(path).getroot():
        if local(group) not in ("PropertyGroup", "ItemDefinitionGroup") or not applies(group, configuration, platform):
            continue
        for node in group:
            for leaf in list(node) or [node]:
                if not applies(leaf, configuration, platform):
                    continue
                name = local(leaf) if leaf is node else f"{local(node)}/{local(leaf)}"
                found[name] = (leaf.text or "").strip()
    return found


def check_registration(project: Path) -> None:
    directory = project.parent
    listed = registered(project)
    filters_path = project.with_name(project.name + ".filters")
    if not filters_path.exists():
        problems.append(f"{project.name}: no .filters file.")
        return
    filtered = registered(filters_path)
    assets = ASSET_DIRECTORIES.get(project.stem, set())
    on_disk = set()
    for path in directory.rglob("*"):
        parts = path.relative_to(directory).parts
        if path.is_dir():
            if parts not in assets and (len(parts) > 1 or parts[0] not in SUBDIRECTORIES):
                problems.append(f"{path.relative_to(ROOT)}: project directories are flat (AGENTS.md §2).")
        elif parts[0] == "CompiledShader":
            continue
        elif path.suffix in BANNED_SUFFIXES:
            problems.append(f"{path.relative_to(ROOT)}: use .h or .cpp (R7).")
        elif parts[:-1] in assets and path.suffix in SOURCE_SUFFIXES:
            problems.append(f"{path.relative_to(ROOT)}: assets are not source.")
        elif path.suffix in SOURCE_SUFFIXES or parts[:-1] in assets:
            on_disk.add("\\".join(parts))
            if parts[:-1] in assets:
                continue
            if (path.suffix == ".hlsl") != (parts[0] == "Shader"):
                problems.append(f"{path.relative_to(ROOT)}: HLSL lives in Shader, and only HLSL does.")
            if path.suffix == ".hlsl" and not path.stem.endswith(("VS", "PS")):
                problems.append(f"{path.relative_to(ROOT)}: a shader is named for its stage, VS or PS.")
            if path.name not in FREE_NAMES and not re.fullmatch(r"[A-Z][A-Za-z0-9]*", path.stem):
                problems.append(f"{path.relative_to(ROOT)}: file names are PascalCase (R7).")
    for name in sorted(on_disk - listed.keys()):
        problems.append(f"{project.name}: {name} exists but is not in the project.")
    for name in sorted(listed.keys() - on_disk):
        target = (directory / name.replace("\\", "/")).resolve()
        if target.is_file() or target.is_relative_to(ROOT / "packages"):  # NuGet restores those, and this check runs without them.
            continue
        problems.append(f"{project.name}: {name} is in the project but does not exist.")
    for name in sorted(listed.keys() ^ filtered.keys()):
        problems.append(f"{filters_path.name}: {name} is not in both the project and its filters.")
    for name, group in filtered.items():
        if not group or group in BANNED_FILTERS:
            problems.append(f"{filters_path.name}: {name} needs a filter named for what it does, not '{group}'.")


def check_guid(project: Path, solution_id: str) -> None:
    # Visual Studio derives the GUID of a project in an .slnx from its path, and rewrites the project file when it finds another.
    # An Id in the solution replaces that rule. Visual Studio writes one when it creates a project itself.
    path = project.relative_to(ROOT).as_posix().upper()
    wanted = f"{{{uuid.UUID(bytes_le=hashlib.sha256(path.encode()).digest()[:16])}}}".upper()
    wanted = f"{{{solution_id}}}".upper() if solution_id else wanted
    if settings(project, "Debug").get("ProjectGuid", "").upper() != wanted:
        problems.append(f"{project.name}: ProjectGuid must be {wanted}, or Visual Studio changes the file on opening.")


def check_edges(project: Path) -> None:
    is_test = project.parent.parent.name == "Tests"
    library = project.stem.removesuffix("Tests") if is_test else project.stem
    if library not in LIBRARIES and (is_test or library not in PROGRAMS):
        if is_test or project.stem != "OutpostCommander":
            problems.append(f"{project.name}: {library} is not in LIBRARIES in CheckProjectFiles.py, with what it may build on.")
        return
    if is_test != project.stem.endswith("Tests"):
        problems.append(f"{project.name}: only test libraries end in Tests, and they live in Tests/<Library>Tests.")
    allowed = {**LIBRARIES, **PROGRAMS}[library] | ({library, "Tests"} if is_test else set())
    references = {Path(node.attrib["Include"].replace("\\", "/")).stem for node in ET.parse(project).iter(MSBUILD + "ProjectReference")}
    includes = settings(project, "Debug").get("ClCompile/AdditionalIncludeDirectories", "")
    references |= set(re.findall(r"\$\(SolutionDir\)(\w+)", includes))
    for name in sorted(references - allowed):
        problems.append(f"{project.name}: must not build on {name} (ADR-004).")


def check_settings(project: Path) -> None:
    found = {node.attrib["Include"] for node in ET.parse(project).iter(MSBUILD + "ProjectConfiguration")}
    if found != CONFIGURATIONS:
        problems.append(f"{project.name}: the configurations must be {sorted(CONFIGURATIONS)}, found {sorted(found)}.")
    for platform, instruction_set in INSTRUCTION_SETS.items():
        debug, release = settings(project, "Debug", platform), settings(project, "Release", platform)
        for name in sorted(debug.keys() | release.keys()):
            if name.rpartition("/")[2] in MAY_DIFFER:
                continue
            values = [re.sub(r"\b(?:_DEBUG|NDEBUG);", "", s.get(name, "(absent)")) for s in (debug, release)]
            if values[0] != values[1]:
                problems.append(f"{project.name}: on {platform}, {name} is '{values[0]}' in Debug and '{values[1]}' in Release.")
        for name, wanted in {**REQUIRED, "EnableEnhancedInstructionSet": instruction_set}.items():
            actual = [value for key, value in debug.items() if key.rpartition("/")[2] == name and not key.startswith("FXCompile")]
            if not actual or any(value != wanted for value in actual):
                problems.append(f"{project.name}: on {platform}, {name} must be {wanted}, found {actual or 'nothing'}.")
    # CI builds only x64, so this comparison is what keeps ARM64 from falling behind.
    for configuration in ("Debug", "Release"):
        x64, arm64 = settings(project, configuration, "x64"), settings(project, configuration, "ARM64")
        for name in sorted(x64.keys() | arm64.keys()):
            values = [s.get(name, "(absent)") for s in (x64, arm64)]
            if values[0] != values[1] and name != "ClCompile/EnableEnhancedInstructionSet":
                problems.append(f"{project.name}: {name} is '{values[0]}' in {configuration}|x64 and '{values[1]}' in {configuration}|ARM64.")


def check_names(path: Path) -> None:
    code = COMMENT_OR_STRING.sub(" ", path.read_text(encoding="utf-8"))
    where = path.relative_to(ROOT)
    for match in TYPE.finditer(code):
        name = match.group(1) or match.group(2)
        if BAD_TYPE.search(name):
            problems.append(f"{where}: type {name} carries a prefix or affix (R2).")
    for word in sorted({w for w in re.findall(r"[A-Za-z_]\w*", code) if SPELLINGS.search(w)} - SDK_NAMES):
        problems.append(f"{where}: {word} is not the SDK's spelling (R11).")
    if re.search(r"<wrl/|\bMicrosoft::WRL\b|\bComPtr\b", code):
        problems.append(f"{where}: uses WRL. COM is C++/WinRT here: <winrt/base.h>, winrt::com_ptr and winrt::check_hresult (R12).")
    for pattern, wanted in INSTEAD.items():
        if path.name not in DEBUG_FILES and (found := re.search(pattern, code)):
            problems.append(f"{where}: write {wanted} from Debug.h instead of {found.group().rstrip(' (')} (R15, R18).")
    if path.suffix == ".cpp":
        for name in NAMESPACES:
            count = len(re.findall(rf"(?<![\w:])(?:::)?{name}::", code))
            if count > MAX_QUALIFIED:
                problems.append(f"{where}: {name}:: is written {count} times. Write 'using namespace {name};' below the includes (R10).")


def main() -> int:
    projects = sorted([*ROOT.glob("*/*.vcxproj"), *ROOT.glob("Tests/*/*.vcxproj")])
    solutions = list(ROOT.glob("*.slnx"))
    if not projects or len(solutions) != 1:
        print("Expected one solution and at least one project.")
        return 1
    solution = {p.attrib["Path"].replace("\\", "/"): p.attrib.get("Id", "") for p in ET.parse(solutions[0]).iter("Project")}
    platforms = {node.attrib["Name"] for node in ET.parse(solutions[0]).iter("Platform") if "Name" in node.attrib}
    if platforms != INSTRUCTION_SETS.keys():
        problems.append(f"{solutions[0].name}: the platforms must be {sorted(INSTRUCTION_SETS)}, found {sorted(platforms)}.")
    for name in sorted(solution.keys() ^ {p.relative_to(ROOT).as_posix() for p in projects}):
        problems.append(f"{solutions[0].name}: {name} is not both on disk and in the solution.")

    names = {project.stem for project in projects}
    for name in sorted(LIBRARIES.keys() - {n.removesuffix("Tests") for n in names if n.endswith("Tests")}):
        problems.append(f"{name}: no test library in Tests/{name}Tests.")

    line = re.search(r"^HeaderFilterRegex:\s*'(.*)'", (ROOT / ".clang-tidy").read_text(encoding="utf-8"), re.MULTILINE)
    header_filter = re.compile(line.group(1))
    for project in projects:
        if not header_filter.search(f"{project.parent.name}/Any.h"):
            problems.append(f".clang-tidy: HeaderFilterRegex does not name {project.stem}, so nothing checks its headers.")
        check_registration(project)
        check_edges(project)
        check_guid(project, solution.get(project.relative_to(ROOT).as_posix(), ""))
        check_settings(project)
        for path in sorted(project.parent.glob("*")):
            if path.suffix in (".cpp", ".h"):
                check_names(path)

    for problem in problems:
        print(problem)
    print(f"{len(projects)} projects, {len(problems)} problems.")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
