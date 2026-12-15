using System;
using System.IO;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO.Compression;
using System.Linq;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.Threading.Tasks;
using Newtonsoft.Json.Linq;
using UndertaleModLib.Models;
using UndertaleModLib.Util;

string[] spritesToExport =
{
	"font_card",
	"font_card_s1",
	"font_gameover",
	"gui_card_act",
	"gui_card_oval",
	"gui_curtains",
	"gui_curtains_2",
	"gui_found_you",
	"gui_gameover",
	"gui_gameover_gametime",
	"gui_gameover_messages",
	"gui_gameover_over",
	"gui_hud_kte",
	"gui_hud_lives",
	"gui_static",
	"gui_static_normal",
	"gui_x_head",
	"I_AM_GOD",
	"I_AM_GOD_text",
	"pal_aiz_type1",
	"pal_data_type1",
	"pal_eggman_type1",
	"pal_ghz_type1",
	"pal_sbz_type1",
	"pal_sl1_type1",
	"pal_title_type1",
	"spr_collision",
	"spr_collision_s1",
	"spr_collision_s2",
	"spr_collision_s3",
	"spr_eggman_death",
	"spr_eggman_fall",
	"spr_eggman_idle",
	"spr_eggman_idle2",
	"spr_eggman_jump",
	"spr_eggman_walk",
	"spr_knuckles_balance", // This sprite is bytes different for what reason???
	"spr_knuckles_balance_flip", // This one as well??
	"spr_knuckles_crouch",
	"spr_knuckles_glitch",
	"spr_knuckles_idle",
	"spr_knuckles_lookup",
	"spr_knuckles_nasdown",
	"spr_knuckles_nasidle",
	"spr_knuckles_nasup",
	"spr_knuckles_naswalk",
	"spr_knuckles_punch",
	"spr_knuckles_roll",
	"spr_knuckles_scared_idle",
	"spr_knuckles_scared_walk",
	"spr_knuckles_walk",
	"spr_knuckles_XDeath",
	"spr_obj_breakablewall_editor",
	"spr_obj_breakablewall_ghz",
	"spr_obj_dwayne",
	"spr_obj_fire",
	"spr_obj_fire_go_out",
	"spr_obj_sl_ledge",
	"spr_obj_sl_platform",
	"spr_obj_sl1_dawyne",
	"spr_obj_stairs",
	"spr_obj_swing_sl1_chain",
	"spr_obj_swing_sl1_pendulum",
	"spr_obj_swing_sl1_platform",
	"spr_obj_torch",
	"spr_obj_X_appears_1",
	"spr_obj_X_appears_2",
	"spr_obj_X_chase_1",
	"spr_obj_X_chase_2",
	"spr_obj_X_chase_3",
	"spr_obj_X_death",
	"spr_obj_X_fall",
	"spr_obj_X_loom",
	"spr_obj_X_phantom_1",
	"spr_obj_X_phantom_2",
	"spr_obj_X_phantom_3",
	"spr_obj_X_SL1",
	"spr_obj_X_time_over",
	"spr_obj_X_wake",
	"spr_tails_balance",
	"spr_tails_balance_flip",
	"spr_tails_crouch",
	"spr_tails_crouch_normal",
	"spr_tails_dash",
	"spr_tails_glare_walk",
	"spr_tails_idle",
	"spr_tails_idle_aiz",
	"spr_tails_idle_normal",
	"spr_tails_idle_x",
	"spr_tails_lookup",
	"spr_tails_lookup_normal",
	"spr_tails_push",
	"spr_tails_roll",
	"spr_tails_run",
	"spr_tails_scared_push",
	"spr_tails_skid",
	"spr_tails_tail_idle",
	"spr_tails_tail_type1",
	"spr_tails_tail_type2",
	"spr_tails_tail_type3",
	"spr_tails_trip",
	"spr_tails_walk",
	"spr_tails_walk_normal",
	"spr_tails_XDeath",
	"tex_aiz_anitile00",
	"tex_aiz_anitile01",
	"tex_aiz_anitile02",
	"tex_aiz_anitile03",
	"tex_aiz_anitile04",
	"tex_aiz_anitile05",
	"tex_aiz_bg00",
	"tex_aiz_bg01",
	"tex_aiz_bg02",
	"tex_aiz_bg03",
	"tex_aiz_bg04",
	"tex_aiz_bg05",
	"tex_aiz_bg06",
	"tex_aiz_bg07",
	"tex_aiz_bg08",
	"tex_aiz_enter",
	"tex_aiz_tile00",
	"tex_aiz_tile01",
	"tex_aiz_tile02",
	"tex_aiz_tile03",
	"tex_aiz_tile04",
	"tex_aiz_tile05",
	"tex_aiz_tile06",
	"tex_aiz_tile07",
	"tex_aiz_tile08",
	"tex_aiz_tileset",
	"tex_data_bg00",
	"tex_data_bg01",
	"tex_data_bg02",
	"tex_data_bg03",
	"tex_data_bg04",
	"tex_data_bg05",
	"tex_data_bg06",
	"tex_data_bg07",
	"tex_data_bg08",
	"tex_data_bg09",
	"tex_data_bg10",
	"tex_data_bg11",
	"tex_data_cursor",
	"tex_data_eggman_slot",
	"tex_data_knuckles_slot",
	"tex_data_lock",
	"tex_data_slot",
	"tex_data_tails_slot",
	"tex_dot_bg00",
	"tex_dot_tileset",
	"tex_eggman_data_slot",
	"tex_ghz_bg00",
	"tex_ghz_decoration",
	"tex_ghz_easteregg",
	"tex_ghz_tile00",
	"tex_ghz_tile01",
	"tex_ghz_tile02",
	"tex_ghz_tile03",
	"tex_ghz_tile04",
	"tex_ghz_tile05",
	"tex_ghz_tile06",
	"tex_ghz_tile07",
	"tex_ghz_tile08",
	"tex_ghz_tile09",
	"tex_ghz_tile10",
	"tex_ghz_tile11",
	"tex_ghz_tile12",
	"tex_ghz_tileset",
	"tex_Iamgod",
	"tex_Iamrealistic",
	"tex_knuckles_data_slot",
	"tex_sbz_tileset",
	"tex_sbz_tileset2",
	"tex_sl_bg00",
	"tex_sl_bg01",
	"tex_sl_bg02",
	"tex_sl_bg03",
	"tex_sl_bg04",
	"tex_sl_bg05",
	"tex_sl_bg06",
	"tex_sl_bg07",
	"tex_sl_bg08",
	"tex_sl_bg09",
	"tex_sl_bg10",
	"tex_sl_bg11",
	"tex_sl_bg12",
	"tex_sl_bg13",
	"tex_sl_bg14",
	"tex_sl1_tileset",
	"tex_sl2_bg",
	"tex_sl2_bloodtileset",
	"tex_tails_data_slot",
	"tex_title_copyright",
	"tex_title_logo1",
	"tex_title_logo2",
	"tex_title_sonic0",
	"tex_title_sonic1",
	"tex_title_sonic2",
	"tex_title_sonic3"
};

string[] soundsToExport =
{
	"BrimstoneTheme",
	"DotDotDot",
	"Drowning",
	"HideAndSeek",
	"HillTheme",
	"MenuTheme1",
	"MenuTheme2",
	"MenuTheme3",
	"QuartzQuadrant",
	"ScrapBrainTheme",
	"SecretLevel2Theme",
	"sfxBloodwipe1",
	"sfxBloodwipe2",
	"sfxBloodwipe3",
	"sfxComputerShatter",
	"sfxEggmanDeath",
	"sfxEnterHiddenLevel",
	"sfxEnterLevel",
	"sfxFail",
	"sfxiamgodlaugh",
	"sfxKnucklesDeath",
	"sfxKnucklesKicked",
	"sfxKnucklesPunch",
	"sfxLand",
	"sfxLaugh",
	"sfxRiser1",
	"sfxRiser2",
	"sfxRiser3",
	"sfxRiser4",
	"sfxRiser5",
	"sfxRiser6",
	"sfxRiser7",
	"sfxStatic",
	"sfxTailsBoneBreak",
	"sfxTailsBroken",
	"sfxTailsDeath",
	"sfxThunder",
	"sfxXAppear1",
	"sfxXAppear2",
	"TitleTheme",
	"XEncounterTheme"
};

EnsureDataLoaded();

string yyp = null;

for (string folder = Path.GetDirectoryName(ScriptPath); folder != null && yyp == null; folder = Path.GetDirectoryName(folder))
{
	if (File.Exists(Path.Combine(folder, "SONIC.yyp")))
	{
		yyp = Path.Combine(folder, "SONIC.yyp");
	}
}

yyp ??= PromptLoadFile("yyp", "Orbinaut YYP|SONIC.yyp");

if (string.IsNullOrEmpty(yyp) || !File.Exists(yyp))
{
	ScriptError("Couldn't find the Orbinaut YYP file.");
	return;
}

string root = Path.GetDirectoryName(yyp);
var spritesInData = Data.Sprites.Where(x => x != null).GroupBy(x => x.Name.Content).ToDictionary(g => g.Key, g => g.First());
var backgroundsInData = Data.Backgrounds.Where(x => x != null).GroupBy(x => x.Name.Content).ToDictionary(g => g.Key, g => g.First());
var soundsInData = Data.Sounds.Where(x => x != null).GroupBy(x => x.Name.Content).ToDictionary(g => g.Key, g => g.First());
var tilesetOf = new Dictionary<string, string>();

if (Directory.Exists(Path.Combine(root, "tilesets")))
{
	foreach (string tilesetFile in Directory.GetFiles(Path.Combine(root, "tilesets"), "*.yy", SearchOption.AllDirectories))
	{
		string imageSprite = Read(tilesetFile)["spriteId"]?["name"]?.ToString();
		if (imageSprite != null)
		{
			tilesetOf[imageSprite] = Path.GetFileNameWithoutExtension(tilesetFile);
		}
	}
}

var missingFrames = new ConcurrentBag<string>();
var missingSounds = new ConcurrentBag<string>();
var errorsThrown = new ConcurrentBag<string>();

SetProgressBar(null, "Exporting assets", 0, spritesToExport.Length + soundsToExport.Length);
StartProgressBarUpdater();

using (var worker = new TextureWorker())
{
	await Task.Run(() => Parallel.ForEach(spritesToExport.Distinct(), spriteName => ExportSprite(spriteName, worker)));
}
foreach (string soundName in soundsToExport.Distinct())
{
	ExportSound(soundName);
	IncrementProgress();
}
await StopProgressBarUpdater();
HideProgressBar();

string finalMessage = $"Finished! Please read the note in the project. Remember to import the extensions if you haven't!";

var missingFramesList = missingFrames.OrderBy(x => x).ToList();
if (missingFramesList.Count > 0)
{
	string str = string.Join("\n", missingFramesList.Take(20));
	finalMessage += $"\n\nSome sprite frames weren't in the data.win file, so a transparent sprite was created.\n\n{str}";
}
var missingSoundsList = missingSounds.OrderBy(x => x).ToList();
if (missingSounds.Count > 0)
{
	string str = string.Join("\n", missingSoundsList.Take(20));
	finalMessage += $"\n\nSome sounds weren't in the data.win file.\n\n{str}";
}
var errorsList = errorsThrown.OrderBy(x => x).ToList();
if (errorsList.Count > 0)
{
	string str = string.Join("\n", errorsList.Take(20));
	finalMessage += $"\n\nSome errors happened while exporting. These were probably my fault.\n\n{str}";
}

ScriptMessage(finalMessage);

JToken Read(string path) => JToken.Parse(File.ReadAllText(path));

void ExportSprite(string name, TextureWorker worker)
{
	try
	{
		string yyFile = Path.Combine(root, "sprites", name, name + ".yy");
		string folder = Path.GetDirectoryName(yyFile);
		JToken yy = Read(yyFile);
		var frames = yy["frames"].Select(f => f["name"].ToString()).ToList();
		string layer = yy["layers"][0]["name"].ToString();
		
		UndertaleTexturePageItem[] textures = Array.Empty<UndertaleTexturePageItem>();
		if (spritesInData.TryGetValue(name, out UndertaleSprite sprite))
		{
			textures = sprite.Textures.Select(t => t?.Texture).ToArray();
		}
		else if (backgroundsInData.TryGetValue(tilesetOf.GetValueOrDefault(name, name), out UndertaleBackground bg))
		{
			textures = new[] {bg.Texture};
		}
		
		for (int i = 0; i < frames.Count; i++)
		{
			string frameFile = Path.Combine(folder, frames[i] + ".png");
			string layerFile = Path.Combine(folder, "layers", frames[i], layer + ".png");
			Directory.CreateDirectory(Path.GetDirectoryName(layerFile));
			
			if (i < textures.Length && textures[i] != null)
			{
				worker.ExportAsPNG(textures[i], frameFile, null, true);
			}
			else
			{
				ExportAsTransparentPNG(frameFile, (int) yy["width"], (int) yy["height"]);
				missingFrames.Add($"{name} in frame {i + 1}");
			}
			File.Copy(frameFile, layerFile, true);
		}
		IncrementProgressParallel();
	}
	catch (Exception e)
	{
		errorsThrown.Add($"{name}: {e.Message}");
	}
}

void ExportSound(string name)
{
	try
	{
		string yyFile = Path.Combine(root, "sounds", name, name + ".yy");
		string fileName = Read(yyFile)["soundFile"]?.ToString() ?? name + ".wav";
		byte[] audio = soundsInData.TryGetValue(name, out UndertaleSound sound) ? sound.AudioFile?.Data : null;
		
		if (audio == null)
		{
			missingSounds.Add(name);
		}
		File.WriteAllBytes(Path.Combine(Path.GetDirectoryName(yyFile), fileName), audio);
	}
	catch (Exception e)
	{
		errorsThrown.Add($"{name}: {e.Message}");
	}
}

void ExportAsTransparentPNG(string path, int width, int height)
{
	using (Bitmap bmp = new Bitmap(width, height, PixelFormat.Format32bppArgb))
	{
		using (Graphics g = Graphics.FromImage(bmp))
		{
			g.Clear(Color.FromArgb(0, 0, 0, 0));
		}
		bmp.Save(path, ImageFormat.Png);
	}
}
