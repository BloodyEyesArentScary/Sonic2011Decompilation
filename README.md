***A Sonic.EXE 2011 decompilation***, yay.  
You can play it [here!](https://gamejolt.com/games/sonic/783884)

This is kinda of a fork of [Sonic 2011 Unenigmatic](https://github.com/ButterscotchRunner/SONIC2011Unenigmatic) but with some changes so it also dumps the other necessary files to build it.

## Requirements!

* [Git](https://git-scm.com/install/)
* [GameMaker v2023.2.1.75](https://gms.yoyogames.com/GameMaker-Installer-2023.2.1.75.exe)
* [Orbinaut Framework R1.3](https://github.com/TrianglyRU/OrbinautFramework/releases/download/archive/OrbinautFramework_1.3.zip)
* [UndertaleModTool v0.8.4.1](https://github.com/UnderminersTeam/UndertaleModTool/releases/tag/0.8.4.1)
* CMake and MinGW-w64
* [Window Commands](https://yellowafterlife.itch.io/gamemaker-window-commands)
* [NAudio 1.10.0](https://www.nuget.org/api/v2/package/NAudio/1.10.0)

## Installation

1. Git clone/Download ZIP this repo.  
2. Start `Build.bat` to compile `inject.exe` and `hook.dll`  
3. After successfully compiling `inject.exe`, drag and drop `sonic.exe` in it or type in CMD `inject.exe sonic.exe`. It should dump all needed files right away.  
4. Open **Orbinaut 1.3.** Read **INSTALLING_AND_TROUBLESHOOTING** before proceeding. Save it as *"SONIC"* and close GameMaker when finished saving.  
5. Paste `Sonic2011Orbinaut.patch` to the root folder of your Orbinaut project and apply it using `git apply --unidiff-zero`  
6. When the patch is applied, open datawin.dump with UTMT. Go to Scripts > Run other script... and select `Sonic2011AssetDump.csx`. Select the decomp's YYP file and wait.  
7. After asset exporting finishes, select the following data:  
	* `NAudio.dll`  
	* `Jumpscare.mp4`  
	* `DefenderScan.exe`  
	* And the *"Resources"* folder which should have the end sequence audio files.  
	And drop them in the `datafiles` folder.  
8. Import the extensions `window_command_hook` and `MrCatalyseurGM` as well. Don't import their YY files since its already in their folders.  
9. Open the YYP. Done! Have fun with this mess.  

Not affiliated with SEGA, the game creators or anyone involved in external tools. All credit goes to its respective owners. I own nothing. Don't use this or any piece of code from this repository for malicious intents, please. This is for analysis and modding purposes only.  
Credit is not needed, but it would be cool. 
  
> Remember, bloody eyes are not scary!  
  
***NOTE: This will be deleted immediately upon the creators' request.***
