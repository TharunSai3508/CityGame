# Learnings: plugins, build and packaging (UE 5.9)

Read from the installed engine source unless marked "tested".

## Stage 0
**Toolchain**
- `Engine/Config/Windows/Windows_SDK.json` lists preferred, minimum and banned compiler versions. Read it before installing Visual Studio.
- `Engine/Config/Android/Android_SDK.json` does the same for the NDK. 5.9 uses r27c.
- `Saved/Logs/AutoSDKInfo.txt` shows which platforms UnrealBuildTool thinks it can build.

**Plugin loading**
- Each module in a `.uplugin` has a `LoadingPhase`. In order: EarliestPossible, PostConfigInit, PostSplashScreen, PreEarlyLoadingScreen, PreLoadingScreen, PreDefault, Default, PostDefault, PostEngineInit. `None` means it is not loaded automatically.

**Slate panels**
- Register a dockable tab with `FGlobalTabmanager::Get()->RegisterNomadTabSpawner`, and menu entries from a `UToolMenus::RegisterStartupCallback`. To be tried in stage 1.

**Where custom steps can attach**
- UnrealBuildTool: `PreBuildSteps` and `PostBuildSteps` in the `.uplugin` or `.uproject`.
- AutomationTool: `CustomStageCopyHandler`, `CustomStagingHandler` and `CustomDeploymentHandler` in `AutomationUtils`.
- Android: a `.Build.cs` adds `AdditionalPropertiesForReceipt.Add("AndroidPlugin", <path to UPL xml>)`. The XML has sections such as `androidManifestUpdates`, `buildGradleAdditions`, `proguardAdditions`, `prebuildCopies`, `resourceCopies`, `soLoadLibrary` and `gameActivityOnCreateAdditions`.

**Packaging (tested 2027-01-01)**
- `RunUAT BuildCookRun -skipbuild -cook -stage -pak -archive` packages a content-only project with no Visual Studio, because it uses the prebuilt `UnrealGame` files. Empty project, DX11 only: 136 s, 923 MB, 0 errors.
- Start the package with the launcher named after the project (`MyProject.exe` in that test). Running `Engine/Binaries/Win64/UnrealGame.exe` directly exited with code 3, probably because nothing tells it which project to load.
- `-AdditionalCookerOptions=-ini:Engine:[Section]:Key=Value` overrides a setting for one cook without editing files. A leading `-` on the key removes an array entry, for example `-D3D12TargetedShaderFormats=PCD3D_SM6`.
- These overrides affect the cook only. The packaged game still read DX12 from the project config and fell back to DX11 on start.
- Shader formats dominate cook time. A cook with SM6 and path tracing was stopped while still compiling global shaders.

**Building C++ (tested 2027-01-01)**
- `Build.bat CityGameEditor CityGame Win64 Development "-Project=<path>"` builds both targets in one run: 149 s from clean here. The quoted `-Target="... -Project=..."` form failed because the project path contains a space.
- A `Runtime` module is compiled for both targets. An `Editor` module is compiled only for the editor target, so editor code cannot reach the packaged game.
- Module load order follows `LoadingPhase`: `CityCore` (PreDefault) loaded before the other five (Default).
- `UnrealEditor-Cmd -run=pythonscript -script=<file> -EnablePlugins=PythonScriptPlugin` creates assets without opening the editor, and without adding the Python plugin to the project.
- `UnrealEditor-Cmd <project> "-ExecCmds=Automation RunTests City.Core; Quit" -unattended -nullrhi` runs tests without a window. The filter matches any part of a test name, so `City.` also matches engine tests containing "Capacity."

**Game and plugin notes (stage 1)**
- Unreal refuses to build editor modules while any editor window is open, even the start screen without a project. The game target still builds.
- A tagged console variable change can be undone: `Set(value, priority, tag)`, then `UnsetAllConsoleVariablesWithTag(tag)`.
- Assets that are named only in a settings file are not followed by the cooker. `DirectoriesToAlwaysCook` in `DefaultGame.ini` includes the tier assets.
- Windows performance counters (`GPU Process Memory`) give the graphics memory of one process, and include shared memory on integrated graphics.
- A packaged game can start without becoming the active window. It is visible and receives the mouse wheel, but no keys, and Slate's `IsActive()` still says true. Use `FPlatformApplicationMisc::IsThisApplicationForeground()` instead. `Tools/TestInput.ps1` checks the camera with real keys and mouse.
