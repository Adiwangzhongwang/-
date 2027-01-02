-- Adds the comfyatmosphere controls to the options window, on a page of their own: Video -> Atmosphere. The
-- clouds' controls are on it too (2026-10-11, the owner); from 2026-10-10 they had a Clouds page under it.
--
-- This client's options panel is data-driven, as the ComfyGrass addon describes: GameOptions is a global
-- table, and OptionsFrame.lua builds each page from it (both in patch-9.mpq). An entry with `options` is
-- a page in the list on the left, and one without is a heading (Video, Sound, Interface). So each page is
-- one entry, put after Shaders, and each control is one table entry with a cvar. The list shows 18 rows
-- and the client uses 15, so the page fits without scrolling the list. Until 2026-09-29 the controls
-- were added to the Shaders page.
--
-- The panel calls SetCVar while a slider moves, and comfyatmos.dll reads the CVars a few times a second, so
-- a change shows in the world at once. Cancel puts the old values back the same way.
--
-- comfyatmos.dll registers the CVars, with the values in comfyatmos.ini as their defaults. So the page's
-- Defaults button puts the ini values back. The settings window's Defaults button does the same, but only
-- for the section being shown (2026-12-23, the owner). Each tooltip gives the default too.
--
-- Without the DLL the CVars do not exist, and GetCVar raises an error for a CVar that does not exist.
-- The panel calls GetCVar for every entry on a page, so an entry for a missing CVar would break the
-- whole page. The controls are added only when the DLL has registered its CVars, and each one
-- only if its own CVar exists: an older DLL has fewer of them than this addon.
--
-- Without the DLL the addon says nothing. A launcher that turns the mod off removes its dlls.txt line
-- and leaves this folder, so a message here would repeat at every login.
--
-- The client saves the values to Config.wtf itself, and only the ones moved away from their default
-- (measured: a thickness of 85 was written, fog at its default 1 was not). So a setting nobody moved
-- still follows comfyatmos.ini, and the addon keeps no copy of its own.

COMFYATMOSPHERE_CATEGORY       = "大气氛围";
COMFYATMOSPHERE_MASTER         = "大气效果";
COMFYATMOSPHERE_VOLUME         = "体积光";
COMFYATMOSPHERE_VOLUME_STRENGTH = "体积光强度";
COMFYATMOSPHERE_VOLUME_QUALITY = "体积光质量";
COMFYATMOSPHERE_VOLUME_DENSITY = "光线密度";
COMFYATMOSPHERE_VOLUME_DISTANCE = "光照距离";
COMFYATMOSPHERE_VOLUME_DIRECTION = "朝向太阳的光";
COMFYATMOSPHERE_LAMPS          = "灯光";
COMFYATMOSPHERE_LAMP_GLOW      = "灯光光晕";
COMFYATMOSPHERE_LAMP_DISTANCE  = "灯光距离";
COMFYATMOSPHERE_LANTERN_LIGHT  = "灯笼光照";
COMFYATMOSPHERE_TORCH_LIGHT    = "火把光照";
COMFYATMOSPHERE_INDOOR_LAMPS   = "室内灯光";
COMFYATMOSPHERE_LAMPS_DAY      = "白天灯光";
COMFYATMOSPHERE_SPELL_LIGHT    = "技能光照";
COMFYATMOSPHERE_SPELL_LIGHT_GLOW = "技能光照强度";
COMFYATMOSPHERE_SPELL_LIGHT_SURFACE = "技能光照地面亮度";
COMFYATMOSPHERE_SPELL_LIGHT_REACH = "技能光照距离";
COMFYATMOSPHERE_SUN_SHADOWS    = "太阳阴影";
COMFYATMOSPHERE_SUN_SHADOW_STRENGTH = "太阳阴影强度";
COMFYATMOSPHERE_SHADOWS_NIGHT  = "夜间阴影";
COMFYATMOSPHERE_SHADOWS_UNIT_STRENGTH = "角色阴影强度";
COMFYATMOSPHERE_SHADOWS_BODY   = "角色背面阴影";
COMFYATMOSPHERE_SHADOW_ON_WATER = "水面阴影";
COMFYATMOSPHERE_SUN_GLIDE      = "太阳平滑";
COMFYATMOSPHERE_SHADOWS_WORLD  = "世界/物件阴影";
COMFYATMOSPHERE_SHADOWS_UNITS  = "玩家/生物阴影";
COMFYATMOSPHERE_SHADOW_LOCK    = "固定阴影角度";
COMFYATMOSPHERE_SHADOW_TILT    = "阴影角度";
COMFYATMOSPHERE_SHADOW_RISE_FROM = "低太阳起始角度";
COMFYATMOSPHERE_SHADOW_HIGHEST = "太阳最高角度";
COMFYATMOSPHERE_SUNLIGHT       = "阳光";
COMFYATMOSPHERE_TREE_SHADE     = "树木阴影强度";
COMFYATMOSPHERE_FOLIAGE_SIZE   = "植被阴影尺寸";
COMFYATMOSPHERE_FOLIAGE_EDGE   = "植被阴影边缘";
COMFYATMOSPHERE_FOLIAGE_SELF   = "植被自身阴影";
COMFYATMOSPHERE_FOLIAGE_UNITS  = "生物在植被上的阴影";
COMFYATMOSPHERE_WATER          = "水面效果";
COMFYATMOSPHERE_WATER_SPLIT    = "独立水域颜色";
COMFYATMOSPHERE_WATER_SEA_HEADING  = "海水颜色：";
COMFYATMOSPHERE_WATER_SEA_R    = "海水 R";
COMFYATMOSPHERE_WATER_SEA_G    = "海水 G";
COMFYATMOSPHERE_WATER_SEA_B    = "海水 B";
COMFYATMOSPHERE_WATER_LAKE_HEADING = "湖泊颜色：";
COMFYATMOSPHERE_WATER_LAKE_R   = "湖泊 R";
COMFYATMOSPHERE_WATER_LAKE_G   = "湖泊 G";
COMFYATMOSPHERE_WATER_LAKE_B   = "湖泊 B";
COMFYATMOSPHERE_WATER_SUNSET   = "夕阳水面";
COMFYATMOSPHERE_WATER_ZONE_SATURATION = "水面饱和度";
COMFYATMOSPHERE_WATER_CLARITY  = "水体清澈度";
COMFYATMOSPHERE_WATER_BRIGHT   = "水面亮度";
COMFYATMOSPHERE_WATER_REFLECT  = "天空倒影";
COMFYATMOSPHERE_WATER_BEND     = "水下扭曲";
COMFYATMOSPHERE_WATER_COVER    = "水下遮挡";
COMFYATMOSPHERE_WATER_WAKE     = "尾迹";
COMFYATMOSPHERE_WATER_RIPPLE_DEPTH = "静止涟漪深度";
COMFYATMOSPHERE_WATER_RIPPLE_MOVING = "移动涟漪深度";
COMFYATMOSPHERE_WATER_RIPPLE_SPREAD = "静止涟漪范围";
COMFYATMOSPHERE_WATER_RIPPLE_SPREAD_MOVING = "移动涟漪范围";
COMFYATMOSPHERE_WATER_JUMP_RIPPLE = "落水涟漪";
COMFYATMOSPHERE_GAME_GLOW = "游戏泛光";
COMFYATMOSPHERE_WATER_FOAM     = "泡沫";
COMFYATMOSPHERE_WATER_FOAM_DRAWN = "绘制泡沫";
COMFYATMOSPHERE_WATER_FOAM_SIZE = "泡沫尺寸";
COMFYATMOSPHERE_WATER_FOAM_REACH = "泡沫延伸";
COMFYATMOSPHERE_WATER_FOAM_EDGE = "泡沫破碎";
COMFYATMOSPHERE_WATER_WAKE_FOAM = "尾迹泡沫";
COMFYATMOSPHERE_WATER_SHIP_WAKE = "船只尾迹";
COMFYATMOSPHERE_WATER_SHIP_FORWARD = "船只尾迹前移";
COMFYATMOSPHERE_WATER_SHIP_DEPTH = "船只尾迹深度";
COMFYATMOSPHERE_WATER_OBJECT_FOAM = "物件泡沫";
COMFYATMOSPHERE_WATER_LAKE_SWASH = "湖泊涌浪";
COMFYATMOSPHERE_WATER_LAKE_FOAM = "湖泊泡沫";
COMFYATMOSPHERE_WATER_LAKE_WAVES = "湖泊波浪";
COMFYATMOSPHERE_WATER_RAIN = "水面雨点";
COMFYATMOSPHERE_LIGHTHOUSES = "灯塔";
COMFYATMOSPHERE_LIGHTHOUSE_BEAM = "灯塔光束";
COMFYATMOSPHERE_LH_BEACON = "灯塔灯室光";
COMFYATMOSPHERE_LH_LENGTH = "光束长度";
COMFYATMOSPHERE_LH_DISTANCE = "灯塔可见距离";
COMFYATMOSPHERE_LH_WIDTH = "光束宽度";
COMFYATMOSPHERE_LH_SPREAD = "光束扩散";
COMFYATMOSPHERE_LH_SPEED = "光束转速";
COMFYATMOSPHERE_LH_TWO = "双光束";
COMFYATMOSPHERE_LH_GLINT = "灯塔水面闪光";
COMFYATMOSPHERE_LH_FACE = "波面强度";
COMFYATMOSPHERE_LH_TILT = "波面倾斜";
COMFYATMOSPHERE_LH_SOFT = "波面柔和度";
COMFYATMOSPHERE_LH_WEDGE = "水面光带宽度";
COMFYATMOSPHERE_WATER_OBJECT_FOAM_WIDTH = "物件泡沫宽度";
COMFYATMOSPHERE_WATER_OPEN_FOAM = "开阔水面泡沫";
COMFYATMOSPHERE_WATER_OPEN_FOAM_AMOUNT = "开阔水面泡沫量";
COMFYATMOSPHERE_WATER_SWASH    = "涌浪";
COMFYATMOSPHERE_WATER_SWASH_HEIGHT = "涌浪高度";
COMFYATMOSPHERE_WATER_SWASH_LENGTH = "涌浪长度";
COMFYATMOSPHERE_WATER_SWASH_SPEED  = "涌浪速度";
COMFYATMOSPHERE_WATER_WET_SAND = "湿沙";
COMFYATMOSPHERE_WATER_WET_SAND_DISTANCE = "湿沙距离";
COMFYATMOSPHERE_WATER_GLINT    = "阳光反光";
COMFYATMOSPHERE_WATER_MOON_GLINT = "月光反光";
COMFYATMOSPHERE_WATER_GLINT_SIZE = "反光范围";
COMFYATMOSPHERE_WATER_EDGE     = "水岸白线";
COMFYATMOSPHERE_WATER_EDGE_WIDTH = "水岸白线宽度";
COMFYATMOSPHERE_WAVE_HEIGHT    = "波浪高度";
COMFYATMOSPHERE_WAVE_SIZE      = "波浪长度";
COMFYATMOSPHERE_SHADE_TINT     = "阴影色调";
COMFYATMOSPHERE_SUN_TINT       = "阳光暖色";
COMFYATMOSPHERE_SHADOW_RESOLUTION = "阴影分辨率";
COMFYATMOSPHERE_SHADOW_SOFTNESS = "阴影柔和度";
COMFYATMOSPHERE_SHADOW_EVERY   = "阴影重绘间隔";
COMFYATMOSPHERE_SHADOW_NEAR    = "近处阴影距离";
COMFYATMOSPHERE_RAYS           = "阳光光束";
COMFYATMOSPHERE_RAYS_STRENGTH  = "光束强度";
COMFYATMOSPHERE_RAYS_SOFTEN    = "光束柔和度";
COMFYATMOSPHERE_RAYS_SMOOTH    = "光束平滑";
COMFYATMOSPHERE_TYNDALL        = "丁达尔效应";
COMFYATMOSPHERE_DEBUG_VIEW     = "调试视图";
COMFYATMOSPHERE_NIGHT_STRENGTH = "夜间强度";
COMFYATMOSPHERE_NIGHT_DARKNESS = "夜间黑暗度";
COMFYATMOSPHERE_SPELL_BRIGHTNESS = "夜间技能亮度";
COMFYATMOSPHERE_RAIN_DARKNESS = "雨天黑暗度";
COMFYATMOSPHERE_MOONLIGHT      = "月光色调";
COMFYATMOSPHERE_COLOR          = "颜色效果";
COMFYATMOSPHERE_DAY_SATURATION = "白天饱和度";
COMFYATMOSPHERE_NIGHT_SATURATION = "夜晚饱和度";
COMFYATMOSPHERE_CLOUDS         = "云";
COMFYATMOSPHERE_CLOUD_COVER    = "云量";
COMFYATMOSPHERE_CLOUD_SHAPES_ON = "云朵造型";
COMFYATMOSPHERE_CLOUD_SHAPES   = "云朵造型几率";
COMFYATMOSPHERE_CLOUD_SOFTNESS = "云朵柔和度";
COMFYATMOSPHERE_CLOUD_BILLOWS  = "云朵造型起伏";
COMFYATMOSPHERE_CLOUD_CLEARING = "云朵造型镂空";
COMFYATMOSPHERE_CLOUD_CUTOUT_WIDTH = "镂空宽度";
COMFYATMOSPHERE_CLOUD_SHAPE_SIZE = "云朵造型尺寸";
COMFYATMOSPHERE_CLOUD_RESHAPE  = "云朵变形";
COMFYATMOSPHERE_CLOUD_PUFFINESS = "云朵蓬松度";
COMFYATMOSPHERE_CLOUD_SPEED    = "云朵速度";
COMFYATMOSPHERE_CLOUD_TRANSITION = "云朵过渡时间";
COMFYATMOSPHERE_CLOUD_SCALE    = "云朵大小";
COMFYATMOSPHERE_CLOUD_LAYER_SOFTNESS = "云层柔和度";
COMFYATMOSPHERE_MIST           = "雾";
COMFYATMOSPHERE_MIST_DENSITY   = "雾浓度";
COMFYATMOSPHERE_MIST_HEIGHT    = "雾层高度";
COMFYATMOSPHERE_MIST_BRIGHTNESS = "雾亮度";
COMFYATMOSPHERE_MIST_SUN       = "雾中阳光";
COMFYATMOSPHERE_MIST_TOWARD    = "雾朝阳方向";
COMFYATMOSPHERE_MIST_HORIZON   = "地平线雾光";
COMFYATMOSPHERE_MIST_REACH     = "雾的可见距离";
COMFYATMOSPHERE_MIST_SKY       = "天空中的雾";
COMFYATMOSPHERE_MIST_PATCHES   = "雾的斑块感";
COMFYATMOSPHERE_MIST_LOW       = "低地薄雾";
COMFYATMOSPHERE_MIST_WATER     = "水面薄雾";
COMFYATMOSPHERE_MIST_MORNING   = "晨雾";
COMFYATMOSPHERE_MIST_LAMPS     = "雾中灯光";
COMFYATMOSPHERE_MIST_WIND      = "风速";
COMFYATMOSPHERE_MIST_WIND_DIR  = "风向";
COMFYATMOSPHERE_GRASS          = "草";
COMFYATMOSPHERE_GRASS_WIND     = "风吹草动";
COMFYATMOSPHERE_GRASS_SPEED    = "草浪速度";
COMFYATMOSPHERE_GRASS_WAVE     = "草浪波长";
COMFYATMOSPHERE_GRASS_WIND_DIR = "草的风向";
COMFYATMOSPHERE_GRASS_LEAN     = "草倾斜度";
COMFYATMOSPHERE_GRASS_PARTING  = "草丛分开";
COMFYATMOSPHERE_GRASS_RADIUS   = "草丛分开半径";
COMFYATMOSPHERE_FOLIAGE_DENSITY = "植被密度";

local ENTRIES = {
	-- name is a KEY, not a string: the panel does _G[option.name] to get the label.
	{
		-- Every effect at once. The panel can make a control depend on one CVar only, and the others
		-- depend on their own boxes, so they stay movable while this is off; they do nothing then.
		name = "COMFYATMOSPHERE_MASTER",
		desc = "一次开关本页所有效果。关闭后，画面与未安装本模组时相同。",
		type = "checkbutton",
		cvar = "comfyAtmosphere",
	},
	{
		name = "COMFYATMOSPHERE_VOLUME",
		desc = "阳光照到的雾气会发亮，被树叶和墙壁遮住的地方则保持昏暗。",
		type = "checkbutton",
		cvar = "comfyVolume",
		warning = "这些设置中最耗帧率的一项：它需要从太阳的角度把世界再绘制一遍。",
	},
	{
		name = "COMFYATMOSPHERE_VOLUME_STRENGTH",
		desc = "被照亮的雾有多亮。",
		type = "slider",
		cvar = "comfyVolumeStrength",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Three positions: 1 low, 2 medium, 3 high. Without numberLabels the panel labels the ends Low
		-- and High (OptionsFrame.lua in patch-9.mpq).
		name = "COMFYATMOSPHERE_VOLUME_QUALITY",
		desc = "数值越低，运行越快。",
		type = "slider",
		cvar = "comfyVolumeQuality",
		dependency = { "comfyVolume", "1" },
		minval = 1,
		maxval = 3,
		step = 1,
	},
	{
		-- Thousandths: comfyatmos.dll divides by 1000 for [volume] density (15 is 0.015).
		name = "COMFYATMOSPHERE_VOLUME_DENSITY",
		desc = "空气的浓稠程度。越高，穿过树间的光柱越亮。",
		type = "slider",
		cvar = "comfyVolumeDensity",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 40,
		step = 1,
		numberLabels = 1,
	},
	{
		-- Yards, [volume] maxDistance. Shorter samples the air more finely: sharper shafts close by.
		name = "COMFYATMOSPHERE_VOLUME_DISTANCE",
		desc = "光晕能延伸多远（码）。越短，近处的光柱越清晰。",
		type = "slider",
		cvar = "comfyVolumeDistance",
		dependency = { "comfyVolume", "1" },
		minval = 50,
		maxval = 250,
		step = 10,
		numberLabels = 1,
	},
	{
		-- Thousandths: comfyatmos.dll divides by 1000 for [volume] anisotropy (25 is 0.025).
		name = "COMFYATMOSPHERE_VOLUME_DIRECTION",
		desc = "0 表示各个方向的光晕相同。越高，朝太阳方向看时越亮。",
		type = "slider",
		cvar = "comfyVolumeDirection",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 500,
		step = 5,
		numberLabels = 1,
	},
	{
		-- The fog rides on the light's march. Without the light the march runs for the fog alone, with no
		-- shadow map (2026-10-02).
		name = "COMFYATMOSPHERE_MIST",
		desc = "贴地而卧、越高越稀薄的雾。太阳会照亮它。开启体积光后，被树木和墙壁遮挡处会显出光柱。",
		type = "checkbutton",
		cvar = "comfyMist",
	},
	{
		-- Ten-thousandths a yard: comfyatmos.dll divides by 10000 for [fog] density (40 is 0.004).
		name = "COMFYATMOSPHERE_MIST_DENSITY",
		desc = "贴地雾的浓度。越高，看得越近。",
		type = "slider",
		cvar = "comfyMistDensity",
		dependency = { "comfyMist", "1" },
		minval = 0,
		maxval = 200,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Yards, [fog] height: the fog thins by 2.7 times every this many yards up.
		name = "COMFYATMOSPHERE_MIST_HEIGHT",
		desc = "雾层的高度（码）。越低越贴地；越高则弥漫在空中。",
		type = "slider",
		cvar = "comfyMistHeight",
		dependency = { "comfyMist", "1" },
		minval = 5,
		maxval = 200,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: [fog] brightness, the sky's light on the fog (the game's fog colour times this).
		name = "COMFYATMOSPHERE_MIST_BRIGHTNESS",
		desc = "背光处雾的亮度。100 为游戏原本的雾色。",
		type = "slider",
		cvar = "comfyMistBrightness",
		dependency = { "comfyMist", "1" },
		minval = 0,
		maxval = 200,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Tenths: comfyatmos.dll divides by 10 for [fog] sunLight (40 is 4).
		name = "COMFYATMOSPHERE_MIST_SUN",
		desc = "太阳照亮雾的程度。",
		type = "slider",
		cvar = "comfyMistSun",
		dependency = { "comfyMist", "1" },
		minval = 0,
		maxval = 200,
		step = 5,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [fog] toward (2026-10-08).
		name = "COMFYATMOSPHERE_MIST_TOWARD",
		desc = "朝太阳方向看时雾变亮的程度，背向时则变暗。0 表示各方向相同。",
		type = "slider",
		cvar = "comfyMistToward",
		dependency = { "comfyMist", "1" },
		minval = 0,
		maxval = 90,
		step = 5,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [fog] horizonGlow (2026-10-08).
		name = "COMFYATMOSPHERE_MIST_HORIZON",
		desc = "太阳偏低时，雾沿地平线泛出阳光色彩的程度，太阳正下方最亮。0 为无。",
		type = "slider",
		cvar = "comfyMistHorizon",
		dependency = { "comfyMist", "1" },
		minval = 0,
		maxval = 200,
		step = 10,
		numberLabels = 1,
	},
	{
		-- Yards, [fog] reach. Past it the game's own fog is the far wall.
		name = "COMFYATMOSPHERE_MIST_REACH",
		desc = "雾能聚集的最远距离（码）。越低，越能看远开阔的陆地与海面。",
		type = "slider",
		cvar = "comfyMistReach",
		dependency = { "comfyMist", "1" },
		minval = 100,
		maxval = 2000,
		step = 50,
		numberLabels = 1,
	},
	{
		-- Yards, [fog] skyDistance: how far a line of sight to the sky gathers fog.
		name = "COMFYATMOSPHERE_MIST_SKY",
		desc = "雾对天空的覆盖程度（以雾的码数计）。0 让天空清朗；越高越会遮住地平线。",
		type = "slider",
		cvar = "comfyMistSky",
		dependency = { "comfyMist", "1" },
		minval = 0,
		maxval = 1000,
		step = 25,
		numberLabels = 1,
	},
	{
		-- Percent: [fog] patchiness.
		name = "COMFYATMOSPHERE_MIST_PATCHES",
		desc = "0 为均匀的雾。越高越会碎成一块块，块与块之间是清澈的空气。",
		type = "slider",
		cvar = "comfyMistPatches",
		dependency = { "comfyMist", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: [fog] lowGround. 150 makes a valley 25 yards deep hold 2.5 times the fog.
		name = "COMFYATMOSPHERE_MIST_LOW",
		desc = "山谷和洼地中额外的薄雾。0 为无。",
		type = "slider",
		cvar = "comfyMistLow",
		dependency = { "comfyMist", "1" },
		minval = 0,
		maxval = 400,
		step = 10,
		numberLabels = 1,
	},
	{
		-- Percent: [fog] water. 100 doubles the fog over water.
		name = "COMFYATMOSPHERE_MIST_WATER",
		desc = "河流、湖泊和海面上额外的薄雾。0 为无。",
		type = "slider",
		cvar = "comfyMistWater",
		dependency = { "comfyMist", "1" },
		minval = 0,
		maxval = 400,
		step = 10,
		numberLabels = 1,
	},
	{
		-- Percent: [fog] morning. 100 doubles the fog at dawn and adds half at dusk.
		name = "COMFYATMOSPHERE_MIST_MORNING",
		desc = "黎明时额外的薄雾，黄昏时为其一半。0 为无。",
		type = "slider",
		cvar = "comfyMistMorning",
		dependency = { "comfyMist", "1" },
		minval = 0,
		maxval = 400,
		step = 10,
		numberLabels = 1,
	},
	{
		-- Percent: [fog] lampMist.
		name = "COMFYATMOSPHERE_MIST_LAMPS",
		desc = "浓雾中灯光变亮的程度。0 表示没有变化。",
		type = "slider",
		cvar = "comfyMistLamps",
		dependency = { "comfyMist", "1" },
		minval = 0,
		maxval = 200,
		step = 10,
		numberLabels = 1,
	},
	{
		-- Tenths of a yard a second: comfyatmos.dll divides by 10 for [fog] windSpeed (20 is 2).
		name = "COMFYATMOSPHERE_MIST_WIND",
		desc = "风推动雾块的速度。",
		type = "slider",
		cvar = "comfyMistWind",
		dependency = { "comfyMist", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Degrees, [fog] windDeg: the way the wind blows. 0 north, 90 east.
		name = "COMFYATMOSPHERE_MIST_WIND_DIR",
		desc = "风吹的方向（度）：0 北，90 东，180 南，270 西。",
		type = "slider",
		cvar = "comfyMistWindDir",
		dependency = { "comfyMist", "1" },
		minval = 0,
		maxval = 360,
		step = 15,
		numberLabels = 1,
	},
	{
		-- [lamps] enabled. Night Darkness is drawn in the lamps' pass but stays on without them.
		name = "COMFYATMOSPHERE_LAMPS",
		desc = "灯、蜡烛和火把在空气中发出光晕，并照亮附近的墙壁与地面。需要开启体积光。",
		type = "checkbutton",
		cvar = "comfyLamps",
		dependency = { "comfyVolume", "1" },
	},
	{
		-- [lamps] strength: the glow around lamps, candles and torches and their light on the walls near them.
		name = "COMFYATMOSPHERE_LAMP_GLOW",
		desc = "灯、蜡烛和火把发光并照亮附近墙壁与地面的强度。",
		type = "slider",
		cvar = "comfyLampGlow",
		dependency = { "comfyLamps", "1" },
		minval = 0,
		maxval = 50,
		step = 1,
		numberLabels = 1,
	},
	{
		-- Percent: [lamps] fogReach. 100 fades a lamp's glow as the game fades its lamp sprites in the fog.
		name = "COMFYATMOSPHERE_LAMP_DISTANCE",
		desc = "灯光能照到的距离。100 时与游戏自带的灯光一样随雾淡出。",
		type = "slider",
		cvar = "comfyLampDistance",
		dependency = { "comfyLamps", "1" },
		minval = 50,
		maxval = 400,
		step = 10,
		numberLabels = 1,
	},
	{
		-- Percent: [lamps] lanternLight.
		name = "COMFYATMOSPHERE_LANTERN_LIGHT",
		desc = "路灯、灯笼、蜡烛和吊灯发光并照亮附近地面与墙壁的亮度。",
		type = "slider",
		cvar = "comfyLanternLight",
		dependency = { "comfyLamps", "1" },
		minval = 0,
		maxval = 200,
		step = 1,
		numberLabels = 1,
	},
	{
		-- Percent: [lamps] torchLight. The game lights its models with its own torches already.
		name = "COMFYATMOSPHERE_TORCH_LIGHT",
		desc = "火把、火盆、营火以及 NPC 手持火把发光并照亮附近地面与墙壁的亮度。游戏本就会照亮附近的角色，因此 100 时会被照亮两次。",
		type = "slider",
		cvar = "comfyTorchLight",
		dependency = { "comfyLamps", "1" },
		minval = 0,
		maxval = 200,
		step = 1,
		numberLabels = 1,
	},
	{
		-- Percent: [lamps] indoors.
		name = "COMFYATMOSPHERE_INDOOR_LAMPS",
		desc = "身处建筑内时，灯、蜡烛和火光的亮度。一个房间里往往挤着许多光源。",
		type = "slider",
		cvar = "comfyIndoorLamps",
		dependency = { "comfyLamps", "1" },
		minval = 0,
		maxval = 100,
		step = 1,
		numberLabels = 1,
	},
	{
		-- Percent: [lamps] day, of the night's strength. The change follows the game clock at dusk and dawn.
		name = "COMFYATMOSPHERE_LAMPS_DAY",
		desc = "白天灯、蜡烛和火把的亮度，按夜间亮度的比例计。0 表示白天熄灭。在建筑内则以“室内灯光”为准。",
		type = "slider",
		cvar = "comfyLampsDay",
		dependency = { "comfyLamps", "1" },
		minval = 0,
		maxval = 100,
		step = 1,
		numberLabels = 1,
	},
	{
		-- Spell lights (spelllight.cpp, v8): the "技能光照" checkbox. Off: no spell light at all, exactly as
		-- without the DLL's spelllight code. A night effect: by day the lights are off whatever this says.
		name = "COMFYATMOSPHERE_SPELL_LIGHT",
		desc = "勾选后，夜间施法时手部、飞行中的法术发射物，以及连接施法者与目标的光束，会发出与技能颜色相符的光晕，并照亮周围的地面。取消勾选则完全不生效（与未装技能光照时一致）；白天也不生效。",
		type = "checkbutton",
		cvar = "comfySpellLight",
	},
	{
		-- Spell lights (spelllight.cpp, v8): [spelllight] intensity, percent: the brightness of every spell
		-- light in the air. Only usable while "技能光照" is ticked.
		name = "COMFYATMOSPHERE_SPELL_LIGHT_GLOW",
		desc = "技能光晕在空中的亮度（百分比，100 为默认）。只在勾选“技能光照”后可以调整。",
		type = "slider",
		cvar = "comfySpellLightGlow",
		dependency = { "comfySpellLight", "1" },
		minval = 0,
		maxval = 300,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Spell lights (spelllight.cpp, v8): [spelllight] surface, percent: the brightness of the light on the
		-- ground, walls and models near the effect.
		name = "COMFYATMOSPHERE_SPELL_LIGHT_SURFACE",
		desc = "技能光照亮周围地面、墙壁和模型的亮度（百分比，100 为默认，初始 70）。只在勾选“技能光照”后可以调整。",
		type = "slider",
		cvar = "comfySpellLightSurface",
		dependency = { "comfySpellLight", "1" },
		minval = 0,
		maxval = 300,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Spell lights (spelllight.cpp, v8): [spelllight] reach, percent: how far every spell light reaches
		-- (100 = the reach each part was tuned with).
		name = "COMFYATMOSPHERE_SPELL_LIGHT_REACH",
		desc = "技能光照的照射距离（百分比，100 为默认）。",
		type = "slider",
		cvar = "comfySpellLightReach",
		dependency = { "comfySpellLight", "1" },
		minval = 25,
		maxval = 400,
		step = 5,
		numberLabels = 1,
	},
	{
		-- The sun shadows use the volumetric light's shadow map, so they need it on. While both are on,
		-- the round shadow the game draws under each character is turned off (SyncUnitShadow below).
		name = "COMFYATMOSPHERE_SUN_SHADOWS",
		desc = "树木、建筑和角色会在地面及彼此身上投下阴影。将取代角色脚下的圆形阴影。需要开启体积光。",
		type = "checkbutton",
		cvar = "comfySunShadows",
		dependency = { "comfyVolume", "1" },
	},
	{
		name = "COMFYATMOSPHERE_SHADOWS_WORLD",
		desc = "地形、建筑、树木和装饰物投下阴影。关闭后，地面保留游戏自带的阴影。",
		type = "checkbutton",
		cvar = "comfySunShadowsWorld",
		dependency = { "comfySunShadows", "1" },
	},
	{
		name = "COMFYATMOSPHERE_SHADOWS_UNITS",
		desc = "玩家和生物投下阴影。关闭后，改用游戏自带的圆形阴影。",
		type = "checkbutton",
		cvar = "comfySunShadowsUnits",
		dependency = { "comfySunShadows", "1" },
	},
	{
		name = "COMFYATMOSPHERE_SHADOW_LOCK",
		desc = "阴影全天保持同一角度（与游戏自带阴影一样），不随太阳移动。",
		type = "checkbutton",
		cvar = "comfyShadowLock",
		dependency = { "comfySunShadows", "1" },
	},
	{
		-- Degrees from straight down, [sunshadows] lockTilt.
		name = "COMFYATMOSPHERE_SHADOW_TILT",
		desc = "开启“固定阴影角度”时，光线偏离垂直方向的角度（度）。越小，阴影越短。",
		type = "slider",
		cvar = "comfyShadowTilt",
		dependency = { "comfyShadowLock", "1" },
		minval = 0,
		maxval = 60,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Degrees: [sunshadows] riseFrom (2026-10-14).
		name = "COMFYATMOSPHERE_SHADOW_RISE_FROM",
		desc = "当太阳或月亮低于此角度（度）时，光线角度会随其继续下沉而在接下来 12 度内回升，使阴影保持较短。0 表示不启用。",
		type = "slider",
		cvar = "comfyShadowRiseFrom",
		dependency = { "comfySunShadows", "1", "comfyShadowLock", "0" },
		minval = 0,
		maxval = 30,
		step = 1,
		numberLabels = 1,
	},
	{
		-- Degrees: [sunshadows] highest (2026-10-15).
		name = "COMFYATMOSPHERE_SHADOW_HIGHEST",
		desc = "阴影光线能达到的最高角度（度）：正午时，以及“低太阳起始角度”回升结束时的角度。越小阴影越长；90 为垂直向下。",
		type = "slider",
		cvar = "comfyShadowHighest",
		dependency = { "comfySunShadows", "1", "comfyShadowLock", "0" },
		minval = 10,
		maxval = 89,
		step = 1,
		numberLabels = 1,
	},
	{
		name = "COMFYATMOSPHERE_SUN_SHADOW_STRENGTH",
		desc = "阴影的深浅。",
		type = "slider",
		cvar = "comfySunShadowStrength",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		name = "COMFYATMOSPHERE_SHADOWS_NIGHT",
		desc = "夜间月亮投下的阴影。100 与白天一样深。0 为关闭。",
		type = "slider",
		cvar = "comfySunShadowsNight",
		dependency = { "comfySunShadows", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		name = "COMFYATMOSPHERE_SHADOWS_UNIT_STRENGTH",
		desc = "让玩家和生物的阴影比世界阴影更深，在建筑阴影内也一样。0 表示与世界阴影同深。",
		type = "slider",
		cvar = "comfySunShadowsUnitStrength",
		dependency = { "comfySunShadowsUnits", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: comfyatmos.dll takes it as [sunshadows] bodyShade.
		name = "COMFYATMOSPHERE_SHADOWS_BODY",
		desc = "玩家或生物背光一侧身体上的暗部深度。100 最深。0 为关闭：身体只保留游戏原本的光照。它投下的阴影不受影响。",
		type = "slider",
		cvar = "comfySunShadowsBody",
		dependency = { "comfySunShadowsUnits", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: comfyatmos.dll divides by 100 for [sunshadows] water.
		name = "COMFYATMOSPHERE_SHADOW_ON_WATER",
		desc = "阴影投在水面上的深度（相对于地面阴影），边缘柔和。清澈水面下的水底保留自己的阴影。0 表示水面无阴影。",
		type = "slider",
		cvar = "comfyShadowOnWater",
		dependency = { "comfySunShadows", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Seconds: comfyatmos.dll takes it as [sun] glide.
		name = "COMFYATMOSPHERE_SUN_GLIDE",
		desc = "阴影、光束和光照跟随太阳每步移动所需的最少秒数。天空每个游戏分钟移动太阳一次，每次移动分摊在这一分钟内。0 为立即跟随。",
		type = "slider",
		cvar = "comfySunGlide",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 30,
		step = 1,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [sunshadows] leafShade.
		name = "COMFYATMOSPHERE_TREE_SHADE",
		desc = "树木和灌木阴影的深浅。即使在山丘或高山的阴影里，它们仍然可见。",
		type = "slider",
		cvar = "comfyTreeShade",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Tenths of a yard: comfyatmos.dll divides it by 10 for [sunshadows] foliageRadius (2026-10-08).
		name = "COMFYATMOSPHERE_FOLIAGE_SIZE",
		desc = "地面上的草和蕨类取周围地面（以此值的十分之一码为半径）的明暗，使植物在遮蔽处变暗、在开阔处变亮，而不会出现斑驳光点。0 表示阴影按原本方式落在它们身上。",
		type = "slider",
		cvar = "comfyFoliageShadeSize",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 50,
		step = 1,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [sunshadows] foliageEdge (2026-10-08).
		name = "COMFYATMOSPHERE_FOLIAGE_EDGE",
		desc = "植物在阴影边缘由亮转暗的柔和程度。低值会瞬间切换；高值在更宽的边缘上渐变。",
		type = "slider",
		cvar = "comfyFoliageShadeEdge",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 50,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Tenths of a yard: comfyatmos.dll divides it by 10 for [sunshadows] foliageSlack (2026-10-08).
		name = "COMFYATMOSPHERE_FOLIAGE_SELF",
		desc = "地面上的草和蕨类不会接收比此距离（十分之一码）更近的叶片投下的阴影，包括自身的和邻近的。提高后可避免高蕨类给自己遮阴；更高处的树冠仍会给它遮阴。",
		type = "slider",
		cvar = "comfyFoliageSelfShade",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 50,
		step = 1,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [sunshadows] foliageUnits (2026-10-08).
		name = "COMFYATMOSPHERE_FOLIAGE_UNITS",
		desc = "角色和生物的阴影有多少落在草丛与蕨类上。0 为无，路过者不会在上面留下形状。",
		type = "slider",
		cvar = "comfyFoliageCreatureShadow",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- comfyatmos.dll takes it as [water] enabled.
		name = "COMFYATMOSPHERE_WATER",
		desc = "水的颜色、波浪与阳光反光，岸边的泡沫和湿沙，以及水中人物周围的涟漪。关闭后，游戏绘制自带的水面。",
		type = "checkbutton",
		cvar = "comfyWater",
	},
	{
		-- [water] splitColour (2026-12-22): the sea and lakes each their own deep colour. Off, the sky's colour
		-- for the place and the hour is used as before; on, the six RGB sliders below apply.
		name = "COMFYATMOSPHERE_WATER_SPLIT",
		desc = "独立水域颜色：开启后可以分别设置大海和湖泊（含河流、池塘）的水体颜色，下方六个滑块才可拖动；关闭时按原来的天空取色逻辑。",
		type = "checkbutton",
		cvar = "comfyWaterSplit",
	},
	{
		-- A heading row (only the Atmosphere window draws it; the options page leaves it out).
		name = "COMFYATMOSPHERE_WATER_SEA_HEADING",
		type = "heading",
		cvar = "comfyWaterSplit",
		dependency = { "comfyWaterSplit", "1" },
	},
	{
		name = "COMFYATMOSPHERE_WATER_SEA_R",
		desc = "海水颜色的红色分量（0–255）。深水颜色按该 RGB 的色相显示，亮度与水面亮度设置一致。",
		type = "slider",
		cvar = "comfyWaterSeaR",
		dependency = { "comfyWaterSplit", "1" },
		minval = 0,
		maxval = 255,
		step = 1,
		numberLabels = 1,
	},
	{
		name = "COMFYATMOSPHERE_WATER_SEA_G",
		desc = "海水颜色的绿色分量（0–255）。",
		type = "slider",
		cvar = "comfyWaterSeaG",
		dependency = { "comfyWaterSplit", "1" },
		minval = 0,
		maxval = 255,
		step = 1,
		numberLabels = 1,
	},
	{
		name = "COMFYATMOSPHERE_WATER_SEA_B",
		desc = "海水颜色的蓝色分量（0–255）。",
		type = "slider",
		cvar = "comfyWaterSeaB",
		dependency = { "comfyWaterSplit", "1" },
		minval = 0,
		maxval = 255,
		step = 1,
		numberLabels = 1,
	},
	{
		name = "COMFYATMOSPHERE_WATER_LAKE_HEADING",
		type = "heading",
		cvar = "comfyWaterSplit",
		dependency = { "comfyWaterSplit", "1" },
	},
	{
		name = "COMFYATMOSPHERE_WATER_LAKE_R",
		desc = "湖泊颜色的红色分量（0–255）。湖泊、池塘和河流都使用这组颜色。",
		type = "slider",
		cvar = "comfyWaterLakeR",
		dependency = { "comfyWaterSplit", "1" },
		minval = 0,
		maxval = 255,
		step = 1,
		numberLabels = 1,
	},
	{
		name = "COMFYATMOSPHERE_WATER_LAKE_G",
		desc = "湖泊颜色的绿色分量（0–255）。",
		type = "slider",
		cvar = "comfyWaterLakeG",
		dependency = { "comfyWaterSplit", "1" },
		minval = 0,
		maxval = 255,
		step = 1,
		numberLabels = 1,
	},
	{
		name = "COMFYATMOSPHERE_WATER_LAKE_B",
		desc = "湖泊颜色的蓝色分量（0–255）。",
		type = "slider",
		cvar = "comfyWaterLakeB",
		dependency = { "comfyWaterSplit", "1" },
		minval = 0,
		maxval = 255,
		step = 1,
		numberLabels = 1,
		spaceAfter = 14,    -- a blank row under the lake's sliders, apart from the options after them
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] sunset (2026-10-07).
		name = "COMFYATMOSPHERE_WATER_SUNSET",
		desc = "太阳偏低时，水面额外反射天空红霞的程度。0 为无。",
		type = "slider",
		cvar = "comfyWaterSunset",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 100,
		step = 10,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] zoneSaturation (2026-10-14; the sky's colour since 2026-10-16).
		name = "COMFYATMOSPHERE_WATER_ZONE_SATURATION",
		desc = "水色的浓艳程度。水会取该地点、该时段天空的颜色。0 为灰色，100 为天空本身的颜色。",
		type = "slider",
		cvar = "comfyWaterZoneSaturation",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 300,
		step = 5,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] brightness.
		name = "COMFYATMOSPHERE_WATER_BRIGHT",
		desc = "水面的明暗。反光和泡沫的亮度不受影响。",
		type = "slider",
		cvar = "comfyWaterBright",
		dependency = { "comfyWater", "1" },
		minval = 25,
		maxval = 200,
		step = 5,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] clarity.
		name = "COMFYATMOSPHERE_WATER_CLARITY",
		desc = "能看进水里的深度。200 是 100 的两倍。",
		type = "slider",
		cvar = "comfyWaterClarity",
		dependency = { "comfyWater", "1" },
		minval = 25,
		maxval = 400,
		step = 25,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] reflection.
		name = "COMFYATMOSPHERE_WATER_REFLECT",
		desc = "平视水面时倒映天空的程度。0 只显示水本身的颜色。",
		type = "slider",
		cvar = "comfyWaterReflect",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- comfyatmos.dll takes it as [water] refraction: 100 is half a yard.
		name = "COMFYATMOSPHERE_WATER_BEND",
		desc = "波浪扭曲水下景象的程度。0 为关闭。",
		type = "slider",
		cvar = "comfyWaterBend",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] foam.
		name = "COMFYATMOSPHERE_WATER_FOAM",
		desc = "泡沫的洁白程度：岸边、涟漪上以及尾迹中。越低越能透出水色。0 为关闭。",
		type = "slider",
		cvar = "comfyWaterFoam",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- [water] foamDrawn (2026-10-05): foam made by comfyatmos.dll, or the game's waterfall texture as before.
		name = "COMFYATMOSPHERE_WATER_FOAM_DRAWN",
		desc = "以干净柔和的形状绘制的泡沫，会随时间破碎。关闭后使用游戏自带的泡沫贴图。",
		type = "checkbutton",
		cvar = "comfyWaterFoamDrawn",
		dependency = { "comfyWater", "1" },
	},
	{
		-- Tenths of a yard: comfyatmos.dll divides by 10 for [water] foamCell.
		name = "COMFYATMOSPHERE_WATER_FOAM_SIZE",
		desc = "泡沫形状的大小（十分之一码）。",
		type = "slider",
		cvar = "comfyWaterFoamSize",
		dependency = { "comfyWaterFoamDrawn", "1" },
		minval = 3,
		maxval = 30,
		step = 1,
		numberLabels = 1,
	},
	{
		-- Tenths of a yard: comfyatmos.dll divides by 10 for [water] foamLife.
		name = "COMFYATMOSPHERE_WATER_FOAM_REACH",
		desc = "泡沫从水岸向外延伸的距离（十分之一码）。",
		type = "slider",
		cvar = "comfyWaterFoamReach",
		dependency = { "comfyWaterFoamDrawn", "1" },
		minval = 5,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides by 100 for [water] foamEdge.
		name = "COMFYATMOSPHERE_WATER_FOAM_EDGE",
		desc = "水边泡沫的破碎程度。低值沿岸形成一整条泡沫带；高值则像远处那样碎成小块。",
		type = "slider",
		cvar = "comfyWaterFoamEdge",
		dependency = { "comfyWaterFoamDrawn", "1" },
		minval = 0,
		maxval = 90,
		step = 5,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides by 100 for [water] wakeFoam.
		name = "COMFYATMOSPHERE_WATER_WAKE_FOAM",
		desc = "有人涉水或游泳时溅起的泡沫。0 为无。",
		type = "slider",
		cvar = "comfyWaterWakeFoam",
		dependency = { "comfyWaterFoamDrawn", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- [water] shipWake: a ship's wake as a body's this many times the size; 0 off.
		name = "COMFYATMOSPHERE_WATER_SHIP_WAKE",
		desc = "行驶中船只身后的尾迹，按游泳者尾迹的倍数计。0 为无。",
		type = "slider",
		cvar = "comfyWaterShipWake",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 20,
		step = 1,
		numberLabels = 1,
	},
	{
		-- [water] shipWakeForward: yards ahead of the hull's origin, along its way.
		name = "COMFYATMOSPHERE_WATER_SHIP_FORWARD",
		desc = "尾迹从船体前沿多远开始（码）。",
		type = "slider",
		cvar = "comfyWaterShipForward",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 60,
		step = 1,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides by 100 for [water] shipWakeDepth.
		name = "COMFYATMOSPHERE_WATER_SHIP_DEPTH",
		desc = "船只尾迹波浪的深度（相对于游泳者）。",
		type = "slider",
		cvar = "comfyWaterShipDepth",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 600,
		step = 10,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides by 100 for [water] lakeSwash.
		name = "COMFYATMOSPHERE_WATER_LAKE_SWASH",
		desc = "湖泊、池塘或河流获得多少海面的涌浪与岸浪。0 为无，100 与海面相同。",
		type = "slider",
		cvar = "comfyWaterLakeSwash",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides by 100 for [water] lakeFoam.
		name = "COMFYATMOSPHERE_WATER_LAKE_FOAM",
		desc = "湖泊、池塘或河流获得多少海面的岸边泡沫。100 与海面相同。",
		type = "slider",
		cvar = "comfyWaterLakeFoam",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides by 100 for [water] lakeWaves.
		name = "COMFYATMOSPHERE_WATER_LAKE_WAVES",
		desc = "湖泊、池塘或河流获得多少海面波浪（波浪高度）。0 为平静如镜，100 与海面一样起伏。",
		type = "slider",
		cvar = "comfyWaterLakeWaves",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- [lighthouse] enabled: a beacon and turning beams on the lighthouses at night.
		name = "COMFYATMOSPHERE_LIGHTHOUSES",
		desc = "夜间每座灯塔都有一盏灯，光束环绕旋转。",
		type = "checkbutton",
		cvar = "comfyLighthouses",
	},
	{
		-- A percentage: comfyatmos.dll divides by 100 for [lighthouse] beam.
		name = "COMFYATMOSPHERE_LIGHTHOUSE_BEAM",
		desc = "灯塔光束的亮度。0 表示不额外添加光束。",
		type = "slider",
		cvar = "comfyLighthouseBeam",
		dependency = { "comfyLighthouses", "1" },
		minval = 0,
		maxval = 100,
		step = 2,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides by 100 for [lighthouse] beacon.
		name = "COMFYATMOSPHERE_LH_BEACON",
		desc = "灯室中灯光的亮度。",
		type = "slider",
		cvar = "comfyLighthouseBeacon",
		dependency = { "comfyLighthouses", "1" },
		minval = 0,
		maxval = 300,
		step = 10,
		numberLabels = 1,
	},
	{
		-- Yards: [lighthouse] beamLength.
		name = "COMFYATMOSPHERE_LH_LENGTH",
		desc = "光束的射程（码）。",
		type = "slider",
		cvar = "comfyLighthouseLength",
		dependency = { "comfyLighthouses", "1" },
		minval = 50,
		maxval = 1000,
		step = 25,
		numberLabels = 1,
	},
	{
		-- Yards: [lighthouse] reach.
		name = "COMFYATMOSPHERE_LH_DISTANCE",
		desc = "灯塔灯光可见的距离（码）。在最后四分之一处逐渐淡出。",
		type = "slider",
		cvar = "comfyLighthouseDistance",
		dependency = { "comfyLighthouses", "1" },
		minval = 100,
		maxval = 1500,
		step = 50,
		numberLabels = 1,
	},
	{
		-- Tenths of a yard: comfyatmos.dll divides by 10 for [lighthouse] beamWidth.
		name = "COMFYATMOSPHERE_LH_WIDTH",
		desc = "光束在灯处的粗细（十分之一码）。",
		type = "slider",
		cvar = "comfyLighthouseWidth",
		dependency = { "comfyLighthouses", "1" },
		minval = 1,
		maxval = 50,
		step = 1,
		numberLabels = 1,
	},
	{
		-- Thousandths: comfyatmos.dll divides by 1000 for [lighthouse] beamSpread.
		name = "COMFYATMOSPHERE_LH_SPREAD",
		desc = "光束向外扩散变宽的程度。0 为笔直光束。",
		type = "slider",
		cvar = "comfyLighthouseSpread",
		dependency = { "comfyLighthouses", "1" },
		minval = 0,
		maxval = 150,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Seconds: [lighthouse] beamSpeed.
		name = "COMFYATMOSPHERE_LH_SPEED",
		desc = "光束转一圈所需的秒数。",
		type = "slider",
		cvar = "comfyLighthouseSpeed",
		dependency = { "comfyLighthouses", "1" },
		minval = 2,
		maxval = 60,
		step = 1,
		numberLabels = 1,
	},
	{
		-- [lighthouse] beamCount: 2 with this on, else 1.
		name = "COMFYATMOSPHERE_LH_TWO",
		desc = "第二道光束，与第一道相对。",
		type = "checkbutton",
		cvar = "comfyLighthouseTwoBeams",
		dependency = { "comfyLighthouses", "1" },
	},
	{
		-- A percentage: comfyatmos.dll divides by 100 for [lighthouse] glint.
		name = "COMFYATMOSPHERE_LH_GLINT",
		desc = "灯塔投在水面上的光量：闪光以及被光束照亮的波浪。",
		type = "slider",
		cvar = "comfyLighthouseGlint",
		dependency = { "comfyLighthouses", "1" },
		minval = 0,
		maxval = 300,
		step = 10,
		numberLabels = 1,
	},
	{
		-- A percentage: [lighthouse] faceStrength.
		name = "COMFYATMOSPHERE_LH_FACE",
		desc = "光束扫过水面处波浪的亮度。",
		type = "slider",
		cvar = "comfyLighthouseFace",
		dependency = { "comfyLighthouses", "1" },
		minval = 0,
		maxval = 400,
		step = 10,
		numberLabels = 1,
	},
	{
		-- Thousandths: [lighthouse] faceTilt.
		name = "COMFYATMOSPHERE_LH_TILT",
		desc = "波浪需朝灯塔倾斜多少才能被光束照到。越低被照亮的波浪越多。",
		type = "slider",
		cvar = "comfyLighthouseFaceTilt",
		dependency = { "comfyLighthouses", "1" },
		minval = 0,
		maxval = 300,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Thousandths: [lighthouse] faceSoft.
		name = "COMFYATMOSPHERE_LH_SOFT",
		desc = "被光束照亮的波浪与暗处波浪之间边缘的柔和度。",
		type = "slider",
		cvar = "comfyLighthouseFaceSoft",
		dependency = { "comfyLighthouses", "1" },
		minval = 5,
		maxval = 300,
		step = 5,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides by 100 for [lighthouse] waterWidth.
		name = "COMFYATMOSPHERE_LH_WEDGE",
		desc = "光束照到的水面光带宽度（按光束自身宽度的比例）。光束扩散也会使其变宽。",
		type = "slider",
		cvar = "comfyLighthouseWaterWidth",
		dependency = { "comfyLighthouses", "1" },
		minval = 25,
		maxval = 400,
		step = 5,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides by 100 for [water] rain.
		name = "COMFYATMOSPHERE_WATER_RAIN",
		desc = "下雨时雨点落在水面形成的圆圈。0 为无。",
		type = "slider",
		cvar = "comfyWaterRain",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 200,
		step = 10,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides by 100 for [water] objectFoam.
		name = "COMFYATMOSPHERE_WATER_OBJECT_FOAM",
		desc = "立在水中的物体（木桩、岩石、码头）周围的泡沫。0 为无。",
		type = "slider",
		cvar = "comfyWaterObjectFoam",
		dependency = { "comfyWaterFoamDrawn", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Tenths of a yard: comfyatmos.dll divides by 10 for [water] objectFoamWidth.
		name = "COMFYATMOSPHERE_WATER_OBJECT_FOAM_WIDTH",
		desc = "水中物体周围泡沫向外延伸的距离（十分之一码）。",
		type = "slider",
		cvar = "comfyWaterObjectFoamWidth",
		dependency = { "comfyWaterFoamDrawn", "1" },
		minval = 2,
		maxval = 30,
		step = 1,
		numberLabels = 1,
	},
	{
		-- [water] openFoam: foam on the swell's crests out in deep water.
		name = "COMFYATMOSPHERE_WATER_OPEN_FOAM",
		desc = "深水区浪尖上的泡沫。",
		type = "checkbutton",
		cvar = "comfyWaterOpenFoam",
		dependency = { "comfyWater", "1" },
	},
	{
		-- A percentage: comfyatmos.dll divides by 100 for [water] whitecaps.
		name = "COMFYATMOSPHERE_WATER_OPEN_FOAM_AMOUNT",
		desc = "深水区波浪携带的泡沫量。",
		type = "slider",
		cvar = "comfyWaterOpenFoamAmount",
		dependency = { "comfyWaterOpenFoam", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- comfyatmos.dll takes it as [water] swash, on or off (2026-10-05: a slider whose 5 to 100 changed nothing).
		name = "COMFYATMOSPHERE_WATER_SWASH",
		desc = "海水冲上沙滩再退回去，边缘带着泡沫。",
		type = "checkbutton",
		cvar = "comfyWaterSwash",
		dependency = { "comfyWater", "1" },
	},
	{
		-- Hundredths of a yard: comfyatmos.dll divides it by 100 for [water] swashHeight.
		name = "COMFYATMOSPHERE_WATER_SWASH_HEIGHT",
		desc = "海水冲上沙滩的高度。30 可爬升 0.3 码，在缓坡沙滩上约 1.5 码。",
		type = "slider",
		cvar = "comfyWaterSwashHeight",
		dependency = { "comfyWaterSwash", "1" },
		minval = 5,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Yards: comfyatmos.dll takes it as [water] swashLength.
		name = "COMFYATMOSPHERE_WATER_SWASH_LENGTH",
		desc = "一次涌浪沿岸覆盖的长度（码）。越低则涌浪更多、更短，彼此相邻。",
		type = "slider",
		cvar = "comfyWaterSwashLength",
		dependency = { "comfyWaterSwash", "1" },
		minval = 5,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] swashSpeed.
		name = "COMFYATMOSPHERE_WATER_SWASH_SPEED",
		desc = "涌浪到来的频率。100 为每 11 秒一次。",
		type = "slider",
		cvar = "comfyWaterSwashSpeed",
		dependency = { "comfyWaterSwash", "1" },
		minval = 10,
		maxval = 300,
		step = 10,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] wetSand (2026-10-07).
		name = "COMFYATMOSPHERE_WATER_WET_SAND",
		desc = "紧邻水面上方、被浪打湿的沙地变暗的程度。0 为关闭。",
		type = "slider",
		cvar = "comfyWaterWetSand",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Yards: [water] wetSandReach (2026-10-13). Full to half of it, none at it.
		name = "COMFYATMOSPHERE_WATER_WET_SAND_DISTANCE",
		desc = "湿沙显示的距离（码）。在距离的后半段逐渐淡出。",
		type = "slider",
		cvar = "comfyWaterWetSandDistance",
		dependency = { "comfyWater", "1" },
		minval = 20,
		maxval = 300,
		step = 10,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] edgeLine.
		name = "COMFYATMOSPHERE_WATER_EDGE",
		desc = "水与沙交界处那条细白线的亮度。0 为关闭。",
		type = "slider",
		cvar = "comfyWaterEdge",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Tenths of a yard: comfyatmos.dll divides it by 10 for [water] edgeWidth.
		name = "COMFYATMOSPHERE_WATER_EDGE_WIDTH",
		desc = "那条线的宽度（沿沙滩计的十分之一码）。",
		type = "slider",
		cvar = "comfyWaterEdgeWidth",
		dependency = { "comfyWater", "1" },
		minval = 1,
		maxval = 20,
		step = 1,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] glint.
		name = "COMFYATMOSPHERE_WATER_GLINT",
		desc = "太阳在波浪上反光的亮度。0 为关闭。",
		type = "slider",
		cvar = "comfyWaterGlint",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 300,
		step = 10,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] moonGlint.
		name = "COMFYATMOSPHERE_WATER_MOON_GLINT",
		desc = "夜间双月在波浪上反光的亮度。0 为关闭。",
		type = "slider",
		cvar = "comfyWaterMoonGlint",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 300,
		step = 10,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] glintSize.
		name = "COMFYATMOSPHERE_WATER_GLINT_SIZE",
		desc = "日月反光铺开的宽度。200 是 100 的两倍宽。",
		type = "slider",
		cvar = "comfyWaterGlintSize",
		dependency = { "comfyWater", "1" },
		minval = 25,
		maxval = 400,
		step = 25,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] wake.
		name = "COMFYATMOSPHERE_WATER_WAKE",
		desc = "在水中移动者身后的尾迹。0 为关闭。",
		type = "slider",
		cvar = "comfyWaterWake",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] rippleDepth.
		name = "COMFYATMOSPHERE_WATER_RIPPLE_DEPTH",
		desc = "静立水中者周围圆圈看上去的深度。100 为原样；其白线保持不变。",
		type = "slider",
		cvar = "comfyWaterRippleDepth",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 400,
		step = 10,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] rippleDepthMoving.
		name = "COMFYATMOSPHERE_WATER_RIPPLE_MOVING",
		desc = "涉水或游泳者身后圆圈看上去的深度。100 为原样；其白线保持不变。",
		type = "slider",
		cvar = "comfyWaterRippleMoving",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 400,
		step = 10,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] rippleSpread.
		name = "COMFYATMOSPHERE_WATER_RIPPLE_SPREAD",
		desc = "静立水中者周围圆圈扩散的大小。100 为原样。",
		type = "slider",
		cvar = "comfyWaterRippleSpread",
		dependency = { "comfyWater", "1" },
		minval = 10,
		maxval = 300,
		step = 10,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] rippleSpreadMoving.
		name = "COMFYATMOSPHERE_WATER_RIPPLE_SPREAD_MOVING",
		desc = "涉水或游泳者身后圆圈扩散的大小。100 为原样。",
		type = "slider",
		cvar = "comfyWaterRippleSpreadMoving",
		dependency = { "comfyWater", "1" },
		minval = 10,
		maxval = 300,
		step = 10,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] jumpRipple.
		name = "COMFYATMOSPHERE_WATER_JUMP_RIPPLE",
		desc = "跳跃或坠落入水处圆圈的深度。落得越重，圆圈越深。0 为无。",
		type = "slider",
		cvar = "comfyWaterJumpRipple",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 600,
		step = 25,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] cover.
		name = "COMFYATMOSPHERE_WATER_COVER",
		desc = "水面遮挡站立其中角色的程度。0 时腿部与旁边的沙地一样清晰。",
		type = "slider",
		cvar = "comfyWaterCover",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Tenths of a yard: comfyatmos.dll divides it by 10 for [water] waveHeight.
		name = "COMFYATMOSPHERE_WAVE_HEIGHT",
		desc = "深水区浪高（十分之一码）。越靠近岸边越平缓。0 为平静水面。",
		type = "slider",
		cvar = "comfyWaveHeight",
		dependency = { "comfyWater", "1" },
		minval = 0,
		maxval = 30,
		step = 1,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [water] waveScale.
		name = "COMFYATMOSPHERE_WAVE_SIZE",
		desc = "波浪的波长（百分比）。200 是 100 的两倍长。",
		type = "slider",
		cvar = "comfyWaveSize",
		dependency = { "comfyWater", "1" },
		minval = 50,
		maxval = 400,
		step = 25,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [sunshadows] sunlight.
		name = "COMFYATMOSPHERE_SUNLIGHT",
		desc = "让阳光照到之处更亮，最多可提高此百分比。0 表示保持游戏原本的绘制。",
		type = "slider",
		cvar = "comfySunlight",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 50,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: comfyatmos.dll divides by 100 for [sunshadows] shadeTint.
		name = "COMFYATMOSPHERE_SHADE_TINT",
		desc = "阴影会带上天空的清冷蓝色，而不只是变暗。",
		type = "slider",
		cvar = "comfyShadeTint",
		dependency = { "comfySunShadows", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: comfyatmos.dll divides by 100 for [sunshadows] sunTint.
		name = "COMFYATMOSPHERE_SUN_TINT",
		desc = "被阳光照到的地面带上暖色调。",
		type = "slider",
		cvar = "comfySunTint",
		dependency = { "comfySunShadows", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Three positions: 1024, 2048 and 4096 texels a side. The sun shadows use the volumetric light's
		-- shadow map, so they need it on.
		name = "COMFYATMOSPHERE_SHADOW_RESOLUTION",
		desc = "越高阴影越锐利，但更耗帧率。阴影需要开启体积光。",
		type = "slider",
		cvar = "comfyShadowResolution",
		dependency = { "comfyVolume", "1" },
		minval = 1,
		maxval = 3,
		step = 1,
	},
	{
		name = "COMFYATMOSPHERE_SHADOW_SOFTNESS",
		desc = "阴影边缘的柔和度。0 为锐利边缘。",
		type = "slider",
		cvar = "comfyShadowSoftness",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 8,
		step = 1,
		numberLabels = 1,
	},
	{
		name = "COMFYATMOSPHERE_SHADOW_EVERY",
		desc = "阴影贴图每隔这么多帧重绘一次。1 为每帧重绘。越高越省帧率，但移动物体的阴影延迟越明显。",
		type = "slider",
		cvar = "comfyShadowEvery",
		dependency = { "comfyVolume", "1" },
		minval = 1,
		maxval = 8,
		step = 1,
		numberLabels = 1,
	},
	{
		-- Yards, [shadow] nearRange: the sharpest of the three shadow maps reaches this far either side of you.
		name = "COMFYATMOSPHERE_SHADOW_NEAR",
		desc = "你周围多大范围（码）内的阴影最锐利。越高覆盖越远，但近处边缘会更粗糙。",
		type = "slider",
		cvar = "comfyShadowNear",
		dependency = { "comfyVolume", "1" },
		minval = 16,
		maxval = 128,
		step = 8,
		numberLabels = 1,
	},
	{
		name = "COMFYATMOSPHERE_RAYS",
		desc = "从树木和云隙间透下的太阳光束。",
		type = "checkbutton",
		cvar = "comfyRays",
	},
	{
		name = "COMFYATMOSPHERE_RAYS_STRENGTH",
		desc = "光束的亮度。",
		type = "slider",
		cvar = "comfyRaysStrength",
		dependency = { "comfyRays", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- v17 (2027-01-01): the Tyndall effect slider, now the volumetric light's shafts: comfyatmos.dll
		-- reads it as [volume] tyndall (percent). Additive: 0 = exactly the v15 look (plain air
		-- scattering); 100 = the tuned forest beams (1 + 10x the air's sunlight where the line of sight is
		-- broken by shade, 1x in open sun); up to 300 = three times that. The shafts live in the world
		-- (the shadow map), so any view angle shows them. Needs the volumetric light (comfyVolume).
		name = "COMFYATMOSPHERE_TYNDALL",
		desc = "丁达尔效应（阳光/月光穿过树叶、树冠与云隙洒下的光柱）的强度。0 为关闭；100 为默认的林间光束；最高 300 更明显。光柱是三维体积光，无论朝哪个方向看都能看到。",
		type = "slider",
		cvar = "comfyTyndall",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 300,
		step = 5,
		numberLabels = 1,
	},
	{
		name = "COMFYATMOSPHERE_RAYS_SOFTEN",
		desc = "越高，光束来源的光越模糊，使树叶后的光束更稳定。越低光束越锐利。",
		type = "slider",
		cvar = "comfyRaysSoften",
		dependency = { "comfyRays", "1" },
		minval = 0,
		maxval = 16,
		step = 1,
		numberLabels = 1,
	},
	{
		-- A percentage: comfyatmos.dll divides it by 100 for [rays] smooth.
		name = "COMFYATMOSPHERE_RAYS_SMOOTH",
		desc = "越高保留越多上一帧，移动时光束变化越平缓。过高时快速转身会留下拖影。",
		type = "slider",
		cvar = "comfyRaysSmooth",
		dependency = { "comfyRays", "1" },
		minval = 0,
		maxval = 90,
		step = 5,
		numberLabels = 1,
	},
	{
		-- No dependency: it scales both the rays and the light.
		name = "COMFYATMOSPHERE_NIGHT_STRENGTH",
		desc = "夜间的阳光光束与体积光。100 与白天一样强。0 为关闭。",
		type = "slider",
		cvar = "comfyNightStrength",
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: comfyatmos.dll divides by 100 for [night] darkness. It is drawn with the lamps, from the
		-- volumetric light's depth.
		name = "COMFYATMOSPHERE_NIGHT_DARKNESS",
		desc = "夜间世界变暗的程度。灯光仍会照亮附近地面。建筑内不生效。需要开启体积光。",
		type = "slider",
		cvar = "comfyNightDarkness",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 90,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: [night] keepSpells. Recognized spell effects go to their own layer and are added over the
		-- night-darkened world. 100 = daytime brightness at night, 0 = old behaviour.
		name = "COMFYATMOSPHERE_SPELL_BRIGHTNESS",
		desc = "夜晚释放技能时，技能特效保留多少白天的亮度。100 为与白天一样亮，0 为随夜色一起变暗。需要开启体积光和夜间黑暗度。",
		type = "slider",
		cvar = "comfyNightKeepSpells",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: comfyatmos.dll divides by 100 for [night] rain.
		name = "COMFYATMOSPHERE_RAIN_DARKNESS",
		desc = "下雨时夜晚再变暗的程度，天空也一样。游戏原本的雨会让夜晚变成较浅的灰色。",
		type = "slider",
		cvar = "comfyRainDarkness",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 90,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: [night] tint, toward [night] moonColor.
		name = "COMFYATMOSPHERE_MOONLIGHT",
		desc = "夜晚偏蓝的月光感。0 表示只是变暗。",
		type = "slider",
		cvar = "comfyMoonlight",
		dependency = { "comfyVolume", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- [colour] enabled: off, the saturation pass does not run at all.
		name = "COMFYATMOSPHERE_COLOR",
		desc = "白天与夜晚的饱和度。关闭后不消耗性能。",
		type = "checkbutton",
		cvar = "comfyColor",
	},
	{
		-- Percent: [colour] day. The change to Night Saturation follows the game clock, as Night Darkness.
		name = "COMFYATMOSPHERE_DAY_SATURATION",
		desc = "白天色彩的浓艳程度。100 为游戏原样。0 为灰色。",
		type = "slider",
		cvar = "comfyDaySaturation",
		dependency = { "comfyColor", "1" },
		minval = 0,
		maxval = 200,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: [colour] night.
		name = "COMFYATMOSPHERE_NIGHT_SATURATION",
		desc = "夜晚色彩的浓艳程度。100 为游戏原样。0 为灰色。从白天到深夜的变化是渐进的。",
		type = "slider",
		cvar = "comfyNightSaturation",
		dependency = { "comfyColor", "1" },
		minval = 0,
		maxval = 200,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: [colour] gameGlow (gameglow.cpp). Not under Color Effects: it scales the game's own pass.
		name = "COMFYATMOSPHERE_GAME_GLOW",
		desc = "游戏自带“全屏泛光”的强度。100 为游戏原样。0 为无。需要开启全屏泛光。",
		type = "slider",
		cvar = "comfyGameGlow",
		minval = 0,
		maxval = 200,
		step = 5,
		numberLabels = 1,
	},
	{
		name = "COMFYATMOSPHERE_CLOUDS",
		desc = "随风飘动的柔和云朵。偶尔会有云朵变成某种形状。同一地点的所有玩家看到相同的天空。",
		type = "checkbutton",
		cvar = "comfyClouds",
	},
	{
		-- Percent: comfyatmos.dll divides it by 100 for [clouds] cover.
		name = "COMFYATMOSPHERE_CLOUD_COVER",
		desc = "云朵遮盖天空的比例（百分比）。下雨时会更多。",
		type = "slider",
		cvar = "comfyCloudCover",
		dependency = { "comfyClouds", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: [clouds] softness.
		name = "COMFYATMOSPHERE_CLOUD_SOFTNESS",
		desc = "云朵边缘的柔和程度（百分比）。",
		type = "slider",
		cvar = "comfyCloudSoftness",
		dependency = { "comfyClouds", "1" },
		minval = 5,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- [clouds] puffiness, as a percentage.
		name = "COMFYATMOSPHERE_CLOUD_PUFFINESS",
		desc = "云朵呈圆润蓬松积云状的程度（百分比）。0 为平滑的云层与条纹。",
		type = "slider",
		cvar = "comfyCloudPuffiness",
		dependency = { "comfyClouds", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- [clouds] scale, yards.
		name = "COMFYATMOSPHERE_CLOUD_SCALE",
		desc = "云朵的大小，以最大云团的跨度（码）计。越大则云越少、越大。拖动滑块时云会跳变。",
		type = "slider",
		cvar = "comfyCloudScale",
		dependency = { "comfyClouds", "1" },
		minval = 1000,
		maxval = 8000,
		step = 100,
		numberLabels = 1,
	},
	{
		-- [clouds] layerSoftness, as a percentage.
		name = "COMFYATMOSPHERE_CLOUD_LAYER_SOFTNESS",
		desc = "云朵细节被抹平的比例（百分比）。越高越成大片柔和的云团、碎块更少；0 则细碎繁复。",
		type = "slider",
		cvar = "comfyCloudLayerSoftness",
		dependency = { "comfyClouds", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- [clouds] reshape, as a percentage.
		name = "COMFYATMOSPHERE_CLOUD_RESHAPE",
		desc = "云朵在飘动中变形和变薄的程度（百分比）。0 表示移动时保持原形状。",
		type = "slider",
		cvar = "comfyCloudReshape",
		dependency = { "comfyClouds", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- [clouds] windSpeed, yards a second. Every player at one place must have the same to see the same sky.
		name = "COMFYATMOSPHERE_CLOUD_SPEED",
		desc = "云朵随风飘动的速度（码/秒）。拖动滑块时云会跳变。",
		type = "slider",
		cvar = "comfyCloudSpeed",
		dependency = { "comfyClouds", "1" },
		minval = 0,
		maxval = 300,   -- 60 until 2026-10-11 (the owner: "a lot faster")
		step = 5,
		numberLabels = 1,
	},
	{
		-- [clouds] transitionTime, seconds.
		name = "COMFYATMOSPHERE_CLOUD_TRANSITION",
		desc = "云朵在晴天与雨天之间过渡所需的秒数，双向均适用。经过两倍此时间后变化基本完成。",
		type = "slider",
		cvar = "comfyCloudTransition",
		dependency = { "comfyClouds", "1" },
		minval = 1,
		maxval = 60,
		step = 1,
		numberLabels = 1,
	},
	{
		-- [clouds] shapesOn: the shaped clouds at all; the sliders under it are theirs.
		name = "COMFYATMOSPHERE_CLOUD_SHAPES_ON",
		desc = "偶尔会有云朵变成某种形状：科多兽、鲸鱼、螃蟹。它会随风从天边飘来。",
		type = "checkbutton",
		cvar = "comfyCloudShapesOn",
		dependency = { "comfyClouds", "1" },
	},
	{
		-- [clouds] shapes: the percent chance for each patch of sky in each few minutes.
		name = "COMFYATMOSPHERE_CLOUD_SHAPES",
		desc = "云朵变形的频率：乌龟、科多兽、鱼。0 为从不。",
		type = "slider",
		cvar = "comfyCloudShapes",
		dependency = { "comfyCloudShapesOn", "1" },
		minval = 0,
		maxval = 100,   -- 50 until 2026-10-11
		step = 1,
		numberLabels = 1,
	},
	{
		-- [clouds] shapeSize, shown as the whole width in yards (the setting is half of it).
		name = "COMFYATMOSPHERE_CLOUD_SHAPE_SIZE",
		desc = "造型云的跨度大小（码）。造型越大，出现得越稀疏。",
		type = "slider",
		cvar = "comfyCloudShapeSize",
		dependency = { "comfyCloudShapesOn", "1" },
		minval = 1000,
		maxval = 6000,
		step = 100,
		numberLabels = 1,
	},
	{
		-- Percent: [clouds] erode.
		name = "COMFYATMOSPHERE_CLOUD_BILLOWS",
		desc = "云团起伏改变造型云轮廓的程度（百分比）。越高越难看出形状。",
		type = "slider",
		cvar = "comfyCloudShapeBillows",
		dependency = { "comfyCloudShapesOn", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: [clouds] clearing.
		name = "COMFYATMOSPHERE_CLOUD_CLEARING",
		desc = "造型云周围云朵被清空的程度（百分比），使其独立显现。空隙沿造型轮廓分布，边缘蓬松。",
		type = "slider",
		cvar = "comfyCloudClearing",
		dependency = { "comfyCloudShapesOn", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- [clouds] cutoutWidth, as a percentage.
		name = "COMFYATMOSPHERE_CLOUD_CUTOUT_WIDTH",
		desc = "造型云周围空隙自其轮廓向外延伸的宽度（百分比）。0 紧贴轮廓。",
		type = "slider",
		cvar = "comfyCloudCutoutWidth",
		dependency = { "comfyCloudShapesOn", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		name = "COMFYATMOSPHERE_GRASS",
		desc = "草随风摇摆，并朝远离你角色的方向倾斜。石块、卵石、贝壳和骨头保持静止。",
		type = "checkbutton",
		cvar = "comfyGrass",
	},
	{
		-- Percent: comfyatmos.dll divides it by 100 for [grass] scale. The parting does not follow it.
		name = "COMFYATMOSPHERE_GRASS_WIND",
		desc = "风摇动草的强度（百分比）。0 为静止。",
		type = "slider",
		cvar = "comfyGrassWind",
		dependency = { "comfyGrass", "1" },
		minval = 0,
		maxval = 500,
		step = 10,
		numberLabels = 1,
	},
	{
		-- Tenths of a yard a second: [grass] speed.
		name = "COMFYATMOSPHERE_GRASS_SPEED",
		desc = "草浪推进的速度（十分之一码/秒）。",
		type = "slider",
		cvar = "comfyGrassSpeed",
		dependency = { "comfyGrass", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Yards: [grass] wavelength.
		name = "COMFYATMOSPHERE_GRASS_WAVE",
		desc = "相邻两道草浪之间的距离（码）。小值摆动小块草地；大值形成宽阔的草浪。",
		type = "slider",
		cvar = "comfyGrassWaveLength",
		dependency = { "comfyGrass", "1" },
		minval = 4,
		maxval = 60,
		step = 1,
		numberLabels = 1,
	},
	{
		-- Degrees: [grass] directionDeg.
		name = "COMFYATMOSPHERE_GRASS_WIND_DIR",
		desc = "风吹动草的方向（度）。",
		type = "slider",
		cvar = "comfyGrassWindDir",
		dependency = { "comfyGrass", "1" },
		minval = 0,
		maxval = 360,
		step = 15,
		numberLabels = 1,
	},
	{
		-- Percent of the first wave: [grass] lean.
		name = "COMFYATMOSPHERE_GRASS_LEAN",
		desc = "草始终顺风倾斜的程度（按摆动幅度的百分比）。",
		type = "slider",
		cvar = "comfyGrassLean",
		dependency = { "comfyGrass", "1" },
		minval = 0,
		maxval = 100,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Percent: [grass] forceCenter.
		name = "COMFYATMOSPHERE_GRASS_PARTING",
		desc = "草朝远离你角色的方向倾斜的程度（百分比）。0 为无。",
		type = "slider",
		cvar = "comfyGrassParting",
		dependency = { "comfyGrass", "1" },
		minval = 0,
		maxval = 150,
		step = 5,
		numberLabels = 1,
	},
	{
		-- Tenths of a yard: [grass] radius.
		name = "COMFYATMOSPHERE_GRASS_RADIUS",
		desc = "角色周围草丛分开的半径（十分之一码）。",
		type = "slider",
		cvar = "comfyGrassPartingRadius",
		dependency = { "comfyGrass", "1" },
		minval = 5,
		maxval = 60,
		step = 5,
		numberLabels = 1,
	},
	{
		-- The client's own frillDensity, not ours: it works without comfyatmos.dll and is saved by the client. The
		-- ComfyGrass addon put it under World Appearance until 2026-10-06. The client plants
		-- min(frillDensity * 64, 8192) models, so above 128 nothing changes.
		name = "COMFYATMOSPHERE_FOLIAGE_DENSITY",
		desc = "世界生成多少草和地面杂物。消耗帧率，不占内存。",
		type = "slider",
		cvar = "frillDensity",
		minval = 8,
		maxval = 128,
		step = 8,
		numberLabels = 1,
	},
	{
		-- The panel cannot draw a dropdown, so each number is one view, named here and in comfyatmos.log.
		-- The list is kDebugViews in comfyatmos's cvars.cpp: keep the two in the same order.
		name = "COMFYATMOSPHERE_DEBUG_VIEW",
		desc = "用于排错。显示效果的某一个阶段，而不是游戏画面：\n"
			.. "0 关闭\n"
			.. "1 体积光：仅光晕\n"
			.. "2 体积光：每条光线处于阳光中的比例\n"
			.. "3 体积光：阴影贴图\n"
			.. "4 体积光：所读取的深度\n"
			.. "5 太阳阴影：仅暗部\n"
			.. "6 灯光：仅光晕\n"
			.. "7 灯光：读取的距离\n"
			.. "8 灯光：仅照射在表面上的光\n"
			.. "9 阳光光束：遮罩\n"
			.. "10 阳光光束：仅光束\n"
			.. "11 阳光光束：云之前的天空\n"
			.. "12 雾：透过率（白色＝清澈）\n"
			.. "13 雾：仅天空对它的照明\n"
			.. "14 雾：薄雾聚集处（低地、水面）\n"
			.. "15 太阳阴影：找到的物体\n"
			.. "16 水面：按绘制结果叠加在下方内容上：洋红为远端切片，橙色为无贴图绘制，青色为 80 码外的地形\n"
			.. "17 水面：仅泡沫\n"
			.. "18 水面：仅湿沙\n"
			.. "19 水面：下方的内容（红：远处地形，蓝：后面只有天空）\n"
			.. "20 水面：涟漪（红、绿）与尾迹（蓝）\n"
			.. "21 水面：游戏自带水面（红）、其他液体（洋红）、本模组关闭\n"
			.. "22 水面：相对水面的高度，每 0.1 码一条等高线（绿为上方，红为下方，蓝为干格）\n"
			.. "23 水面：涌浪所用的坡度（暗到亮至 0.3，每 0.05 一条线）\n"
			.. "24 太阳阴影：暗部的来源（红为实体，绿为树叶，蓝为山丘）\n"
			.. "25 太阳阴影：山丘后去掉的暗部（红为实体，绿为树叶，蓝为检测处）\n"
			.. "26 太阳阴影：山丘检测的深度（红为山丘前的实体投射者，绿为山丘之后，蓝为山丘后的点）\n"
			.. "27 水面：绘制的泡沫（白）与其存在时间（红），开阔水面泡沫（蓝）\n"
			.. "28 太阳阴影：找到的水面（蓝：水底之上的水深，灰：无，故阴影落在深度所示之处）\n"
			.. "29 水面：其下方的深度（0 到 256 码，蓝到红，1、2、4、8 … 256 处各一条线；斜线为地图深度）\n"
			.. "30 草：弯曲（黑为静止，白为尖端；蓝为来自贴图的部分）\n"
			.. "31 云：造型（红），云层（蓝）\n"
			.. "32 水面：按来源分类的泡沫（红为岸边，绿为物体周围，蓝为尾迹，黄为开阔水面，白为水缘与涟漪）\n"
			.. "33 水面：略去游戏雨滴溅落；其他粒子水下为红、水上为绿\n"
			.. "34 太阳：各效果取用的点：黄为光照，红为阴影的太阳，蓝为另一颗月亮，白为天空自身的精灵\n"
			.. "35 水面：各像素的绘制来源（灰为本模组的水，黄为岸边，红为水下裸露水底，青为泡沫，绿为反光，白为非数值；同色点表示不属于本模组）\n"
			.. "36 水面：波浪（红为坡度，0.2 时满；绿为涌浪高度，平坦处一半，升高一码为满；蓝为白浪）\n"
			.. "37 水面：混合（红为倒影占比×5，绿为透到水底的部分，蓝为水下路径，10 码时为满）",
		type = "slider",
		cvar = "comfyDebugView",
		minval = 0,
		maxval = 37,
		step = 1,
		numberLabels = 1,
	},
};

-- pcall, because GetCVar raises an error for a CVar that does not exist.
local function HasCVar(name)
	local ok, value = pcall(GetCVar, name);
	return ok and value ~= nil;
end

local function DllLoaded()
	return HasCVar("comfyAtmosphere");
end

local function AddControls()
	if type(GameOptions) ~= "table" or not PIXEL_SHADERS then
		return false;
	end

	for _, category in ipairs(GameOptions) do
		if category.name == COMFYATMOSPHERE_CATEGORY then
			return true;    -- already present
		end
	end

	for index, category in ipairs(GameOptions) do
		if category.name == PIXEL_SHADERS and category.options then
			local options = {};
			for _, option in ipairs(ENTRIES) do
				-- Headings ("海水颜色：" ...) are drawn by the Atmosphere window only: the options page builds its
				-- rows from check buttons and sliders.
				if option.type ~= "heading" and HasCVar(option.cvar) then
					table.insert(options, option);
				end
			end
			table.insert(GameOptions, index + 1, { name = COMFYATMOSPHERE_CATEGORY, options = options });
			-- The panel draws its list of pages once, as it loads, which is before this.
			if OptionsFrame_UpdateCategories then
				OptionsFrame_UpdateCategories();
			end
			return true;
		end
	end

	return false;
end

local function Say(text)
	DEFAULT_CHAT_FRAME:AddMessage("|cff88cc88atmos|r: " .. text);
end

-- ---- the time of day (2026-10-07, from comfytime) --------------------------------------------------
--
-- The addon sends "<number> <verb> [value]" in comfyTimeSet: set <hour>, step <steps>, daynight, lock/local <0 or 1>. A new
-- number each time, so the same command twice runs twice; it starts from the clock, so a /reload does not repeat
-- the last number. comfyatmos.dll reads it every frame. It writes "<hour> <state>" into comfyTimeShown in place,
-- which needs the CVar to hold 16 characters, as comfyStats does. State: 0 the server's time ([time] enabled 0),
-- 1 locked, 2 an old comfytime.dll sets it, 3 the addresses did not check out, 4 the computer's local clock.

local TIME_LEN = 16;
local timeNumber = math.floor(GetTime() * 1000);

local function TimeSend(verb, value)
	if not HasCVar("comfyTimeSet") then
		Say("此 comfyatmos.dll 无法设置一天中的时刻。");
		return;
	end
	timeNumber = timeNumber + 1;
	SetCVar("comfyTimeSet", timeNumber .. " " .. verb .. (value and (" " .. value) or ""));
end

-- The hour shown and the state, or nil while the DLL has not written them yet.
local function TimeShown()
	if not HasCVar("comfyTimeShown") then
		return nil;
	end
	local raw = GetCVar("comfyTimeShown") or "";
	if string.len(raw) ~= TIME_LEN then
		-- The game saved it in Config.wtf, and it came back at another length, with no room.
		SetCVar("comfyTimeShown", string.rep(" ", TIME_LEN));
		return nil;
	end
	local _, _, hour, state = string.find(raw, "^%s*([%d%.]+)%s+(%d)");
	if not hour then
		return nil;
	end
	return tonumber(hour), tonumber(state);
end

local function TimeText(hour, live)
	local minutes = math.floor(hour * 60 + (live and 0 or 0.5));
	return string.format("%02d:%02d", math.mod(math.floor(minutes / 60), 24), math.mod(minutes, 60));
end

-- "0" and the server's hour, for Server time. The client counts on from the last hour written, so the DLL writes
-- this one back. GetGameTime gives the server's time also while ours shows.
local function TimeOff()
	local h, m = GetGameTime();
	return "0 " .. string.format("%.4f", h + m / 60);
end

-- A held key steps the time as Ctrl+PageUp does: one step at once, then after 0.35 s one every 0.03 s. With
-- runOnUp the binding gets "up" when the key is let go. A release can be lost (a window over the game), so the
-- repeat also ends after 15 s.
local timeHeld, timeHeldSince, timeLastStep = 0, 0, 0;
local timeRepeat = CreateFrame("Frame");
timeRepeat:Hide();
timeRepeat:SetScript("OnUpdate", function()
	local now = GetTime();
	if timeHeld == 0 or now - timeHeldSince > 15 then
		timeHeld = 0;
		this:Hide();
		return;
	end
	if now - timeHeldSince > 0.35 and now - timeLastStep >= 0.03 then
		TimeSend("step", timeHeld);
		timeLastStep = now;
	end
end);

function ComfyAtmosphere_TimeKey(direction, state)
	if state == "up" then
		if timeHeld == direction then
			timeHeld = 0;
		end
		return;
	end
	TimeSend("step", direction);
	if state == "down" then
		timeHeld, timeHeldSince, timeLastStep = direction, GetTime(), GetTime();
		timeRepeat:Show();
	end
end

function ComfyAtmosphere_DayNight()
	TimeSend("daynight");
end

-- The Time section of the settings window (2026-10-12; the debug panel had these until then). One choice of three:
-- the server's time, the computer's clock, or a fixed hour. The slider and the buttons move the fixed hour, and
-- are dimmed in the other two. The modes are the DLL's states (TimeShown).
local TIME_MODES = {
	{ "Server", "服务器时间", 0, "服务器发送的时刻。所有玩家看到相同的天空。" },
	{ "Computer", "电脑时间", 4, "使用电脑时钟，含时区与夏令时。只有你的客户端会显示。" },
	{ "Fixed", "固定时刻", 1, "用下方滑块设定的时刻。重启后仍会保留。只有你的客户端会显示。" },
};
local timeSection = nil;

local function TimeSectionRefresh()
	if not timeSection then
		return;
	end
	local hour, state = TimeShown();
	local text = timeSection.text;
	if not hour then
		text:SetText("正在等待 comfyatmos.dll");
	elseif state == 0 then
		local h, m = GetGameTime();
		text:SetText("服务器时间：" .. string.format("%02d:%02d", h, m));
	elseif state == 1 then
		text:SetText("固定时刻：" .. TimeText(hour));
	elseif state == 4 then
		text:SetText("电脑时间：" .. TimeText(hour, true));
	elseif state == 2 then
		text:SetText("由 comfytime.dll 设定时间，请移除它");
	else
		text:SetText("未设定（另一个 WoW.exe？）。详见日志");
	end
	for _, mode in ipairs(TIME_MODES) do
		getglobal("ComfyAtmosphereTime" .. mode[1]):SetChecked(state == mode[3]);
	end
	-- In the other modes the slider shows the saved hour, which Fixed hour brings back.
	local slider = ComfyAtmosphereTimeHour;
	if hour and not slider.dragging then
		slider.refreshing = true;
		slider:SetValue(hour);
		slider.refreshing = false;
	end
	local fixed = state == 1;
	slider:EnableMouse(fixed);
	slider:SetAlpha(fixed and 1 or 0.4);
	for _, name in ipairs({ "Earlier", "Later", "DayNight" }) do
		local button = getglobal("ComfyAtmosphereTime" .. name);
		if fixed then button:Enable(); else button:Disable(); end
	end
end

-- The section's controls in parent, from y down; returns the y under them.
local function TimeSectionBuild(parent, y, width)
	local text = parent:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall");
	text:SetPoint("TOPLEFT", parent, "TOPLEFT", 4, y - 4);
	text:SetWidth(width - 8);
	text:SetJustifyH("LEFT");
	y = y - 22;

	for _, mode in ipairs(TIME_MODES) do
		local box = CreateFrame("CheckButton", "ComfyAtmosphereTime" .. mode[1], parent, "UICheckButtonTemplate");
		box:SetWidth(26);
		box:SetHeight(26);
		box:SetPoint("TOPLEFT", parent, "TOPLEFT", 0, y);
		getglobal(box:GetName() .. "Text"):SetText(mode[2]);
		box.comfyMode = mode;
		box:SetScript("OnClick", function()
			local _, state = TimeShown();
			local m = this.comfyMode;
			if state ~= m[3] then
				if m[3] == 0 then
					TimeSend("lock", TimeOff());
				elseif m[3] == 1 then
					TimeSend("lock", "1");
				else
					TimeSend("local", "1");
				end
			end
			-- Ticked at once; the next refresh shows what the DLL did.
			for _, other in ipairs(TIME_MODES) do
				getglobal("ComfyAtmosphereTime" .. other[1]):SetChecked(other == m);
			end
		end);
		box:SetScript("OnEnter", function()
			GameTooltip:SetOwner(this, "ANCHOR_RIGHT");
			GameTooltip:SetText(this.comfyMode[2], 1, 1, 1);
			GameTooltip:AddLine(this.comfyMode[4], NORMAL_FONT_COLOR.r, NORMAL_FONT_COLOR.g, NORMAL_FONT_COLOR.b, 1);
			if this.comfyMode[3] == 0 then
				GameTooltip:AddLine("默认：服务器时间", 0.9, 0.82, 0.5, 1);
			else
				GameTooltip:AddLine("默认：否（默认使用服务器时间）", 0.9, 0.82, 0.5, 1);
			end
			GameTooltip:Show();
		end);
		box:SetScript("OnLeave", function() GameTooltip:Hide(); end);
		y = y - 30;
	end

	-- In quarter hours. The keys and the bindings move it too, so it follows the hour shown.
	local slider = CreateFrame("Slider", "ComfyAtmosphereTimeHour", parent, "OptionsSliderTemplate");
	slider:SetWidth(width - 16);
	slider:SetHeight(17);
	slider:SetPoint("TOPLEFT", parent, "TOPLEFT", 8, y - 16);
	slider:SetMinMaxValues(0, 24);
	slider:SetValueStep(0.25);
	ComfyAtmosphereTimeHourLow:SetText("0");
	ComfyAtmosphereTimeHourHigh:SetText("24");
	ComfyAtmosphereTimeHourText:SetText("时刻");
	slider:SetScript("OnMouseDown", function() this.dragging = true; end);
	slider:SetScript("OnMouseUp", function() this.dragging = false; end);
	slider:SetScript("OnValueChanged", function()
		if this.refreshing then
			return;
		end
		TimeSend("set", string.format("%.4f", this:GetValue()));
	end);
	y = y - 50;

	-- A step either way ([time] step), and Day/Night.
	local function Button(name, label, w, x, onClick)
		local b = CreateFrame("Button", "ComfyAtmosphereTime" .. name, parent, "UIPanelButtonTemplate");
		b:SetWidth(w);
		b:SetHeight(22);
		b:SetPoint("TOPLEFT", parent, "TOPLEFT", x, y);
		b:SetText(label);
		b:SetScript("OnClick", onClick);
	end
	Button("Earlier", "<", 30, 4, function() TimeSend("step", -1); end);
	Button("Later", ">", 30, 38, function() TimeSend("step", 1); end);
	Button("DayNight", "白天/黑夜", 100, 72, function() TimeSend("daynight"); end);
	y = y - 28;

	timeSection = { text = text };
	local wait = 0;
	parent:SetScript("OnUpdate", function()
		wait = wait - arg1;
		if wait > 0 then
			return;
		end
		wait = 0.1;
		TimeSectionRefresh();
	end);
	return y;
end
-- The end of the Time section.

-- The settings window, /atmos options (2026-09-30). The same controls as the Atmosphere page, from the same
-- ENTRIES, in a window of our own: a client with the old options panel (stock 1.12 and most servers other
-- than Turtle) has no page for them. It uses only what stock 1.12 has: the UIPanelScrollFrameTemplate,
-- UICheckButtonTemplate, OptionsSliderTemplate and UIPanelButtonTemplate templates, and Lua 5.0.
--
-- A control sets its CVar as it moves, as the page does, and comfyatmos.dll reads it at once. There is no
-- Cancel: close the window to keep the values. A control whose `dependency` is not met is greyed and does
-- not move.
--
-- The controls are in sections, one word each across the top, as the ComfyUI bank's filters; the chosen
-- one's controls show below (2026-10-01; until then one long list with each control indented under the one it
-- depends on; buttons along the top and then down the left made the window too wide). Atmosphere Effects, the
-- box for all of them, sits above the sections. A control no section names goes to the last section, so a new
-- one is never lost. Debug View is left out: the debug window has it.
local WINDOW_VALUE_TEXT = {
	comfyVolumeQuality = { "低", "中", "高" },
	comfyShadowResolution = { "1024", "2048", "4096" },
};
local WINDOW_SECTIONS = {
	{ "光照", { "comfyVolume", "comfyVolumeStrength", "comfyVolumeQuality", "comfyVolumeDensity",
	             "comfyVolumeDistance", "comfyVolumeDirection" } },
	{ "雾", { "comfyMist", "comfyMistDensity", "comfyMistHeight", "comfyMistBrightness", "comfyMistSun", "comfyMistToward", "comfyMistHorizon",
	           "comfyMistReach", "comfyMistSky", "comfyMistPatches", "comfyMistLow", "comfyMistWater",
	           "comfyMistMorning", "comfyMistLamps", "comfyMistWind", "comfyMistWindDir" } },
	{ "灯光", { "comfyLamps", "comfyLampGlow", "comfyLampDistance", "comfyLanternLight", "comfyTorchLight",
	             "comfyIndoorLamps", "comfyLampsDay", "comfySpellLight", "comfySpellLightGlow", "comfySpellLightSurface", "comfySpellLightReach", "comfyLighthouses", "comfyLighthouseBeam", "comfyLighthouseBeacon", "comfyLighthouseLength", "comfyLighthouseDistance", "comfyLighthouseWidth", "comfyLighthouseSpread", "comfyLighthouseSpeed", "comfyLighthouseTwoBeams", "comfyLighthouseGlint", "comfyLighthouseFace", "comfyLighthouseFaceTilt", "comfyLighthouseFaceSoft", "comfyLighthouseWaterWidth" } },
	{ "阴影", { "comfySunShadows", "comfySunShadowsWorld", "comfySunShadowsUnits", "comfyShadowLock",
	               "comfyShadowTilt", "comfyShadowRiseFrom", "comfyShadowHighest", "comfySunShadowStrength", "comfySunShadowsNight",
	               "comfySunShadowsUnitStrength", "comfySunShadowsBody", "comfyShadowOnWater", "comfySunGlide", "comfyTreeShade", "comfyFoliageShadeSize", "comfyFoliageShadeEdge", "comfyFoliageSelfShade", "comfyFoliageCreatureShadow", "comfySunlight", "comfyShadeTint",
	               "comfySunTint", "comfyShadowResolution", "comfyShadowSoftness", "comfyShadowEvery",
	               "comfyShadowNear" } },
	{ "天空", { "comfyRays", "comfyRaysStrength", "comfyTyndall", "comfyRaysSoften", "comfyRaysSmooth", "comfyNightStrength",
	           "comfyNightDarkness", "comfyNightKeepSpells", "comfyRainDarkness", "comfyMoonlight" } },
	{ "云", { "comfyClouds", "comfyCloudCover", "comfyCloudSoftness", "comfyCloudPuffiness", "comfyCloudScale",
	              "comfyCloudLayerSoftness", "comfyCloudReshape", "comfyCloudSpeed", "comfyCloudTransition",
	              "comfyCloudShapesOn", "comfyCloudShapes", "comfyCloudShapeSize", "comfyCloudShapeBillows",
	              "comfyCloudClearing", "comfyCloudCutoutWidth" } },
	{ "颜色", { "comfyColor", "comfyDaySaturation", "comfyNightSaturation", "comfyGameGlow" } },
	{ "草", { "comfyGrass", "comfyGrassWind", "comfyGrassSpeed", "comfyGrassWaveLength", "comfyGrassWindDir",
	             "comfyGrassLean", "comfyGrassParting", "comfyGrassPartingRadius", "frillDensity" } },
	{ "水面", { "comfyWater", "comfyWaterSplit", "comfyWaterSeaR", "comfyWaterSeaG", "comfyWaterSeaB",
	             "comfyWaterLakeR", "comfyWaterLakeG", "comfyWaterLakeB", "comfyWaterZoneSaturation", "comfyWaterSunset", "comfyWaterBright", "comfyWaterClarity", "comfyWaterReflect", "comfyWaterBend", "comfyWaterCover", "comfyWaterFoam", "comfyWaterFoamDrawn", "comfyWaterFoamSize", "comfyWaterFoamReach", "comfyWaterFoamEdge", "comfyWaterWakeFoam", "comfyWaterShipWake", "comfyWaterShipForward", "comfyWaterShipDepth", "comfyWaterLakeSwash", "comfyWaterLakeFoam", "comfyWaterLakeWaves", "comfyWaterRain", "comfyWaterObjectFoam", "comfyWaterObjectFoamWidth", "comfyWaterOpenFoam", "comfyWaterOpenFoamAmount", "comfyWaterSwash", "comfyWaterSwashHeight", "comfyWaterSwashLength", "comfyWaterSwashSpeed", "comfyWaterWetSand", "comfyWaterWetSandDistance", "comfyWaterWake", "comfyWaterRippleDepth", "comfyWaterRippleMoving", "comfyWaterRippleSpread", "comfyWaterRippleSpreadMoving", "comfyWaterJumpRipple",
	             "comfyWaterEdge", "comfyWaterEdgeWidth",
	             "comfyWaterGlint", "comfyWaterMoonGlint", "comfyWaterGlintSize",
	             "comfyWaveHeight",
	             "comfyWaveSize" } },
	{ "时间", {} },     -- controls of its own (TimeSectionBuild), not CVars
};
local WINDOW_MASTER = "comfyAtmosphere";
-- Left out of this window: Debug View has the debug window (/atmos debug, the Debug button below).
local WINDOW_LEFT_OUT = { comfyDebugView = true };
local WINDOW_WIDTH = 246;
local WINDOW_HEIGHT = 480;
local CONTENT_WIDTH = 198;
local CHIP_HEIGHT = 20;     -- a section's word, as the ComfyUI bank's filters
local CHIP_GAP = 0;

local window = nil;
local windowControls = {};
local windowRefreshing = false;

local function WindowLabel(option)
	return getglobal(option.name) or option.name;
end

local function WindowSliderText(control)
	local value = tonumber(GetCVar(control.option.cvar)) or control.option.minval;
	local names = WINDOW_VALUE_TEXT[control.option.cvar];
	local shown = names and names[value - control.option.minval + 1] or tostring(value);
	getglobal(control.frame:GetName() .. "Text"):SetText(WindowLabel(control.option) .. "：" .. shown);
end

local function WindowRefresh()
	if not window then
		return;
	end
	windowRefreshing = true;
	for _, control in ipairs(windowControls) do
		local option = control.option;
		-- A dependency is pairs of a CVar and the value it needs; every pair must hold.
		local enabled = true;
		if option.dependency then
			for i = 1, table.getn(option.dependency), 2 do
				if GetCVar(option.dependency[i]) ~= option.dependency[i + 1] then
					enabled = false;
				end
			end
		end
		if option.type == "heading" then
			if enabled then
				control.frame:SetTextColor(1, 0.82, 0);
			else
				control.frame:SetTextColor(0.5, 0.5, 0.5);
			end
		elseif option.type == "checkbutton" then
			control.frame:SetChecked(GetCVar(option.cvar) == "1");
			local text = getglobal(control.frame:GetName() .. "Text");
			if enabled then
				control.frame:Enable();
				text:SetTextColor(NORMAL_FONT_COLOR.r, NORMAL_FONT_COLOR.g, NORMAL_FONT_COLOR.b);
			else
				control.frame:Disable();
				text:SetTextColor(GRAY_FONT_COLOR.r, GRAY_FONT_COLOR.g, GRAY_FONT_COLOR.b);
			end
		else
			control.frame:SetValue(tonumber(GetCVar(option.cvar)) or option.minval);
			WindowSliderText(control);
			control.frame:EnableMouse(enabled);
			control.frame:SetAlpha(enabled and 1 or 0.4);
		end
	end
	windowRefreshing = false;
end

-- The default value of a control, as the Defaults button puts it back (comfyatmos.ini's, registered with
-- the CVar by comfyatmos.dll). nil where the client has no GetCVarDefault.
local function WindowDefaultText(option)
	if not GetCVarDefault then
		return nil;
	end
	local ok, value = pcall(GetCVarDefault, option.cvar);
	if not ok or not value then
		return nil;
	end
	if option.type == "checkbutton" then
		return value == "1" and "开启" or "关闭";
	end
	local names = WINDOW_VALUE_TEXT[option.cvar];
	local number = tonumber(value);
	if names and number then
		local shown = names[number - option.minval + 1];
		if shown then
			return shown;
		end
	end
	return tostring(value);
end

local function WindowTooltip()
	local option = this.comfyOption;
	GameTooltip:SetOwner(this, "ANCHOR_RIGHT");
	GameTooltip:SetText(WindowLabel(option), 1, 1, 1);
	if option.desc then
		GameTooltip:AddLine(option.desc, NORMAL_FONT_COLOR.r, NORMAL_FONT_COLOR.g, NORMAL_FONT_COLOR.b, 1);
	end
	local default = WindowDefaultText(option);
	if default then
		GameTooltip:AddLine("默认：" .. default, 0.9, 0.82, 0.5, 1);
	end
	if option.warning then
		GameTooltip:AddLine(option.warning, RED_FONT_COLOR.r, RED_FONT_COLOR.g, RED_FONT_COLOR.b, 1);
	end
	GameTooltip:Show();
end

local function WindowTooltipHide()
	GameTooltip:Hide();
end

-- A grey button, as Turtle's options frame draws its Defaults (UIPanelButtonGrayTemplate, patch-9.mpq): the
-- stock disabled button art with white text. Drawn here from the art itself, so a client without Turtle's
-- template gets the same button.
local function GreyButton(button)
	button:SetNormalTexture("Interface\\Buttons\\UI-Panel-Button-Disabled");
	button:GetNormalTexture():SetTexCoord(0, 0.625, 0, 0.6875);
	button:SetPushedTexture("Interface\\Buttons\\UI-Panel-Button-Disabled-Down");
	button:GetPushedTexture():SetTexCoord(0, 0.625, 0, 0.6875);
	button:SetTextColor(1, 1, 1);
end

local function WindowBuild()
	window = CreateFrame("Frame", "ComfyAtmosphereWindow", UIParent);
	window:SetWidth(WINDOW_WIDTH);
	window:SetHeight(WINDOW_HEIGHT);
	-- At the left of the screen, so the character and the world in the middle stay in view while a value
	-- is moved (2026-10-01).
	window:SetPoint("LEFT", UIParent, "LEFT", 40, 0);
	window:SetFrameStrata("DIALOG");
	window:SetBackdrop({
		bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background",
		tile = true, tileSize = 32,
		insets = { left = 11, right = 12, top = 12, bottom = 11 },
	});
	window:EnableMouse(true);
	window:SetMovable(true);
	window:RegisterForDrag("LeftButton");
	window:SetScript("OnDragStart", function() this:StartMoving(); end);
	window:SetScript("OnDragStop", function() this:StopMovingOrSizing(); end);
	window:SetScript("OnShow", WindowRefresh);
	table.insert(UISpecialFrames, "ComfyAtmosphereWindow");    -- Escape closes it

	-- The window's border on a frame of its own, above the panels: a frame draws its own backdrop under its
	-- children, so the panels reach under this and it covers their outer edges. It takes no mouse. The title
	-- and the close button go above it.
	local rim = CreateFrame("Frame", "ComfyAtmosphereWindowRim", window);
	rim:SetAllPoints(window);
	rim:SetBackdrop({
		edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border",
		edgeSize = 32,
		insets = { left = 11, right = 12, top = 12, bottom = 11 },
	});
	rim:SetFrameLevel(window:GetFrameLevel() + 10);

	local header = rim:CreateTexture(nil, "ARTWORK");
	header:SetTexture("Interface\\DialogFrame\\UI-DialogBox-Header");
	header:SetWidth(256);
	header:SetHeight(64);
	header:SetPoint("TOP", window, "TOP", 0, 12);
	local title = rim:CreateFontString(nil, "OVERLAY", "GameFontNormal");
	title:SetPoint("TOP", header, "TOP", 0, -14);
	title:SetText(COMFYATMOSPHERE_CATEGORY);

	local close = CreateFrame("Button", "ComfyAtmosphereWindowClose", window, "UIPanelCloseButton");
	close:SetPoint("TOPRIGHT", window, "TOPRIGHT", -3, -3);
	close:SetFrameLevel(rim:GetFrameLevel() + 1);

	-- The controls in a panel with no border, and the scroll bar in a bordered column of its own along the
	-- panel's right edge, as Turtle's options frame has its scroll bar.
	local function Box(name, parent, edge, alpha)
		local box = CreateFrame("Frame", name, parent);
		box:SetBackdrop({
			bgFile = "Interface\\Tooltips\\UI-Tooltip-Background",
			edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border",
			tile = true, tileSize = 16, edgeSize = edge,
			insets = { left = edge / 4, right = edge / 4, top = edge / 4, bottom = edge / 4 },
		});
		box:SetBackdropColor(0, 0, 0, alpha);
		box:SetBackdropBorderColor(0.6, 0.6, 0.6, 1);
		return box;
	end
	-- The panel's top is set under the section words, once they are laid out.
	local panel = CreateFrame("Frame", "ComfyAtmosphereWindowPanel", window);   -- holds the layout; no border

	-- A bar across the window, as thick as the window's own frame: the top edge of UI-DialogBox-Border, the
	-- third of its eight pieces, stored on its side, so it is drawn a quarter turn round. The visible bar is
	-- the outer 12 of the piece's 32 pixels, so the strip starts 6 above the line. On the window, under its
	-- border, which covers the bar's ends. (The tooltip border's edge, used first, was far thinner.)
	local function Divider()
		local line = window:CreateTexture(nil, "ARTWORK");
		line:SetTexture("Interface\\DialogFrame\\UI-DialogBox-Border");
		line:SetTexCoord(0.25, 0, 0.375, 0, 0.25, 1, 0.375, 1);
		line:SetHeight(32);
		return line;
	end
	-- Above the buttons.
	local lower = Divider();
	lower:SetPoint("TOPLEFT", window, "BOTTOMLEFT", 6, 46);
	lower:SetPoint("TOPRIGHT", window, "BOTTOMRIGHT", -6, 46);
	panel:SetPoint("BOTTOMRIGHT", window, "BOTTOMRIGHT", -6, 37);

	local scroll = CreateFrame("ScrollFrame", "ComfyAtmosphereWindowScroll", panel, "UIPanelScrollFrameTemplate");
	scroll:SetPoint("TOPLEFT", panel, "TOPLEFT", 6, -4);
	scroll:SetPoint("BOTTOMRIGHT", panel, "BOTTOMRIGHT", -30, 4);
	-- The scroll bar's column: the template puts the bar 6 to 22 pixels right of the frame, so the column runs
	-- from 2 right of it to the panel's inner edge.
	local track = Box("ComfyAtmosphereWindowScrollTrack", panel, 12, 0.3);
	track:SetPoint("TOPLEFT", panel, "TOPRIGHT", -28, -3);
	track:SetPoint("BOTTOMRIGHT", panel, "BOTTOMRIGHT", -3, 3);
	scroll:EnableMouseWheel(true);
	scroll:SetScript("OnMouseWheel", function()
		local bar = getglobal(this:GetName() .. "ScrollBar");
		bar:SetValue(bar:GetValue() - arg1 * 40);
	end);

	-- Each CVar's tab: its section, or the last one with CVars (Time, the last, has controls of its own).
	local sectionOf = {};
	for i, section in ipairs(WINDOW_SECTIONS) do
		for _, cvar in ipairs(section[2]) do
			sectionOf[cvar] = i;
		end
	end
	local count = table.getn(WINDOW_SECTIONS);
	local others = count;
	while others > 1 and table.getn(WINDOW_SECTIONS[others][2]) == 0 do
		others = others - 1;
	end

	-- One control, at y in its frame; returns the y under it.
	local function Add(option, i, parent, x, y, width)
		local name = "ComfyAtmosphereWindowControl" .. i;
		local control = { option = option };
		if option.type == "heading" then
			-- A heading row of a group ("海水颜色：", "湖泊颜色："): plain text, no control (2026-12-22).
			local label = parent:CreateFontString(name .. "Text", "OVERLAY", "GameFontNormal");
			label:SetPoint("TOPLEFT", parent, "TOPLEFT", x + 4, y - 4);
			label:SetText(WindowLabel(option));
			label:SetTextColor(1, 0.82, 0);
			control.frame = label;
			control.heading = true;
			table.insert(windowControls, control);
			return y - 20;
		elseif option.type == "checkbutton" then
			local box = CreateFrame("CheckButton", name, parent, "UICheckButtonTemplate");
			box:SetWidth(26);
			box:SetHeight(26);
			box:SetPoint("TOPLEFT", parent, "TOPLEFT", x, y);
			getglobal(name .. "Text"):SetText(WindowLabel(option));
			box:SetScript("OnClick", function()
				SetCVar(this.comfyOption.cvar, this:GetChecked() and "1" or "0");
				WindowRefresh();
			end);
			control.frame = box;
			y = y - 30;
		else
			local slider = CreateFrame("Slider", name, parent, "OptionsSliderTemplate");
			slider:SetWidth(width - 16);
			slider:SetHeight(17);
			slider:SetPoint("TOPLEFT", parent, "TOPLEFT", x + 8, y - 16);
			slider:SetMinMaxValues(option.minval, option.maxval);
			slider:SetValueStep(option.step);
			local names = WINDOW_VALUE_TEXT[option.cvar];
			getglobal(name .. "Low"):SetText(names and names[1] or tostring(option.minval));
			getglobal(name .. "High"):SetText(names and names[table.getn(names)] or tostring(option.maxval));
			slider:SetScript("OnValueChanged", function()
				if windowRefreshing then
					return;
				end
				local o = this.comfyOption;
				local value = o.minval + math.floor((this:GetValue() - o.minval) / o.step + 0.5) * o.step;
				SetCVar(o.cvar, tostring(value));
				WindowSliderText(this.comfyControl);
			end);
			slider.comfyControl = control;
			control.frame = slider;
			y = y - 50 - (option.spaceAfter or 0);
		end
		control.frame.comfyOption = option;
		control.frame:SetScript("OnEnter", WindowTooltip);
		control.frame:SetScript("OnLeave", WindowTooltipHide);
		table.insert(windowControls, control);
		return y;
	end

	-- Atmosphere Effects, at the top, over every section.
	local chipTop = -32;
	for i, option in ipairs(ENTRIES) do
		if option.cvar == WINDOW_MASTER and HasCVar(option.cvar) then
			Add(option, i, window, 12, chipTop, CONTENT_WIDTH);
			chipTop = chipTop - 30;
		end
	end

	-- The sections: a word each, as the ComfyUI bank's filters are (Storage.lua), flowing across and
	-- wrapping. The chosen one has a gold ground of its own: LockHighlight draws what hovering draws.
	local chips = {};
	local x, line = 0, 0;
	for t = 1, count do
		local chip = CreateFrame("Button", "ComfyAtmosphereWindowSection" .. t, window);
		chip:SetHeight(CHIP_HEIGHT);
		local text = chip:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall");
		text:SetPoint("CENTER", chip, "CENTER", 0, 0);
		text:SetText(WINDOW_SECTIONS[t][1]);
		chip.text = text;
		local w = text:GetStringWidth() + 10;
		chip:SetWidth(w);
		if x > 0 and x + w > WINDOW_WIDTH - 24 then
			x = 0;
			line = line + 1;
		end
		chip:SetPoint("TOPLEFT", window, "TOPLEFT", 12 + x, chipTop - line * (CHIP_HEIGHT + CHIP_GAP));
		x = x + w + CHIP_GAP;
		local sel = chip:CreateTexture(nil, "BACKGROUND");
		sel:SetAllPoints(chip);
		sel:SetTexture(1, 0.82, 0, 0.25);
		sel:Hide();
		chip.sel = sel;
		chip:SetHighlightTexture("Interface\\QuestFrame\\UI-QuestTitleHighlight", "ADD");
		chip.comfyTab = t;
		chips[t] = chip;
	end
	panel:SetPoint("TOPLEFT", window, "TOPLEFT", 6, chipTop - (line + 1) * (CHIP_HEIGHT + CHIP_GAP) - 2);
	-- Under the section words.
	local upper = Divider();
	upper:SetPoint("TOPLEFT", window, "TOPLEFT", 6, chipTop - (line + 1) * (CHIP_HEIGHT + CHIP_GAP) + 4);
	upper:SetPoint("TOPRIGHT", window, "TOPRIGHT", -6, chipTop - (line + 1) * (CHIP_HEIGHT + CHIP_GAP) + 4);

	-- A frame for each section, in the scroll frame's place while it is chosen.
	local contents, heights = {}, {};
	for t = 1, count do
		local content = CreateFrame("Frame", "ComfyAtmosphereWindowContent" .. t, scroll);
		content:SetWidth(CONTENT_WIDTH);
		content:Hide();
		contents[t] = content;
		heights[t] = -4;
	end
	for i, option in ipairs(ENTRIES) do
		if option.cvar ~= WINDOW_MASTER and not WINDOW_LEFT_OUT[option.cvar] and HasCVar(option.cvar) then
			local t = sectionOf[option.cvar] or others;
			local first = table.getn(windowControls) + 1;
			heights[t] = Add(option, i, contents[t], 0, heights[t], CONTENT_WIDTH);
			-- Remember the section each control belongs to, so Defaults can reset just the one shown.
			for k = first, table.getn(windowControls) do
				windowControls[k].section = t;
			end
		end
	end
	for t = 1, count do
		if WINDOW_SECTIONS[t][1] == "时间" then
			heights[t] = TimeSectionBuild(contents[t], heights[t], CONTENT_WIDTH);
		end
	end
	for t = 1, count do
		contents[t]:SetHeight(-heights[t] + 8);
	end

	local function Choose(t)
		for k = 1, count do
			contents[k]:Hide();
			if k == t then
				chips[k].sel:Show();
				chips[k].text:SetTextColor(1, 1, 1);
			else
				chips[k].sel:Hide();
				chips[k].text:SetTextColor(0.7, 0.7, 0.7);
			end
		end
		contents[t]:Show();
		scroll:SetScrollChild(contents[t]);
		scroll:UpdateScrollChildRect();
		getglobal(scroll:GetName() .. "ScrollBar"):SetValue(0);
		window.comfyTab = t;
	end
	for t = 1, count do
		chips[t]:SetScript("OnClick", function() Choose(this.comfyTab); end);
	end
	Choose(window.comfyTab or 1);

	-- The values comfyatmos.dll registered the CVars with, which are comfyatmos.ini's. GetCVarDefault is
	-- not in every 1.12 client, so the button is only there where it is. It puts back only the controls of
	-- the section being shown (2026-12-23, the owner); the master box at the top and the other sections
	-- keep their values.
	if GetCVarDefault then
		local defaults = CreateFrame("Button", "ComfyAtmosphereWindowDefaults", window, "UIPanelButtonTemplate");
		defaults:SetWidth(72);
		defaults:SetHeight(22);
		defaults:SetPoint("BOTTOMLEFT", window, "BOTTOMLEFT", 14, 12);
		defaults:SetText(DEFAULTS or "默认");
		GreyButton(defaults);
		defaults:SetScript("OnClick", function()
			local tab = window.comfyTab or 1;
			for _, control in ipairs(windowControls) do
				if control.section == tab then
					local ok, value = pcall(GetCVarDefault, control.option.cvar);
					if ok and value then
						SetCVar(control.option.cvar, value);
					end
				end
			end
			WindowRefresh();
		end);
		defaults:SetScript("OnEnter", function()
			GameTooltip:SetOwner(this, "ANCHOR_RIGHT");
			GameTooltip:SetText("默认设置", 1, 1, 1);
			GameTooltip:AddLine("只把当前栏目的所有设置还原为默认值，其他栏目不受影响。",
				NORMAL_FONT_COLOR.r, NORMAL_FONT_COLOR.g, NORMAL_FONT_COLOR.b, 1);
			GameTooltip:Show();
		end);
		defaults:SetScript("OnLeave", WindowTooltipHide);
	end
	-- The debug panel (/atmos debug), between the two.
	local debug = CreateFrame("Button", "ComfyAtmosphereWindowDebug", window, "UIPanelButtonTemplate");
	debug:SetWidth(72);
	debug:SetHeight(22);
	debug:SetPoint("BOTTOM", window, "BOTTOM", 0, 12);
	debug:SetText("调试");
	GreyButton(debug);
	debug:SetScript("OnClick", function() ComfyAtmosphere_DebugToggle(); end);
	local done = CreateFrame("Button", "ComfyAtmosphereWindowDone", window, "UIPanelButtonTemplate");
	done:SetWidth(72);
	done:SetHeight(22);
	done:SetPoint("BOTTOMRIGHT", window, "BOTTOMRIGHT", -14, 12);
	done:SetText(CLOSE or "关闭");
	done:SetScript("OnClick", function() window:Hide(); end);

	-- ShaguTweaks' dark mode darkens the frames there when it loads, and this window is built later, on the
	-- first /atmos options: it asks for the same. Nothing happens without ShaguTweaks or with dark mode off.
	if ShaguTweaks and ShaguTweaks.DarkenFrame then
		ShaguTweaks.DarkenFrame(window);
	end

	window:Hide();
end

local function WindowToggle()
	if not DllLoaded() then
		DEFAULT_CHAT_FRAME:AddMessage("|cff88cc88atmos|r: comfyatmos.dll 未加载，因此没有可显示的设置。");
		return;
	end
	if not window then
		WindowBuild();
	end
	if window:IsShown() then
		window:Hide();
	else
		window:Show();
	end
end

-- /atmos: read and set any comfyatmos.ini value (tune.cpp in comfyatmos.dll). /atmos options is the window
-- above and stays in the addon. The command goes to the DLL in
-- the CVar comfyTune as "<number> <text>"; the DLL answers by registering comfyTuneReply<number>, the
-- count of lines, and comfyTuneReply<number>_1 and on, the lines. CVars stay registered until the
-- client closes, /reload included, so each command takes the next number that has no answer yet.
local tuneNumber = 0;
local tuneWaiting = nil;
local tuneUntil = 0;
-- Commands given while one waits for its answer, sent in order as the answers come (2026-10-04). They were
-- refused ("still waiting for the last answer"): a macro or a test sending several at once lost some, and a
-- test's sun elevation went missing that way.
local tuneQueue = {};
local TuneSend;

-- Notices: lines the DLL starts on its own (the benchmark's start and end, F12), as comfyNotice1, comfyNotice2
-- and on. Those already registered when the addon loads were printed before a /reload, so they are skipped.
local noticeNext = 1;
while HasCVar("comfyNotice" .. noticeNext) do
	noticeNext = noticeNext + 1;
end
local noticeFrame = CreateFrame("Frame");
local noticeWait = 0;
noticeFrame:SetScript("OnUpdate", function()
	noticeWait = noticeWait - arg1;
	if noticeWait > 0 then
		return;
	end
	noticeWait = 0.5;
	while HasCVar("comfyNotice" .. noticeNext) do
		Say(GetCVar("comfyNotice" .. noticeNext));
		noticeNext = noticeNext + 1;
	end
end);

local tuneFrame = CreateFrame("Frame");
tuneFrame:Hide();
tuneFrame:SetScript("OnUpdate", function()
	if not tuneWaiting then
		this:Hide();
		return;
	end
	local count = HasCVar("comfyTuneReply" .. tuneWaiting) and tonumber(GetCVar("comfyTuneReply" .. tuneWaiting));
	if count then
		for i = 1, count do
			local name = "comfyTuneReply" .. tuneWaiting .. "_" .. i;
			if HasCVar(name) then
				Say(GetCVar(name));
			end
		end
	elseif GetTime() < tuneUntil then
		return;
	else
		Say("comfyatmos.dll 没有回应。");
	end
	tuneWaiting = nil;
	SetCVar("comfyTune", "");
	if table.getn(tuneQueue) > 0 then
		TuneSend(table.remove(tuneQueue, 1));
		return;
	end
	this:Hide();
end);

TuneSend = function(msg)
	repeat
		tuneNumber = tuneNumber + 1;
	until not HasCVar("comfyTuneReply" .. tuneNumber);
	tuneWaiting = tuneNumber;
	tuneUntil = GetTime() + 3;
	SetCVar("comfyTune", tuneNumber .. " " .. (msg or ""));
	tuneFrame:Show();
end;

-- True while an /atmos command waits for its answer or others wait behind it (2026-10-09): the test tool's
-- ComfyTest sends a run of them without a pause and waits on this before its next line.
function ComfyAtmosphere_TuneBusy()
	return tuneWaiting ~= nil or table.getn(tuneQueue) > 0;
end

SLASH_COMFYATMOS1 = "/atmos";
-- /atmos stats: comfyatmos.dll's figures on screen, for finding faults. The DLL writes them into the CVar
-- comfyStats once a second as name=value; pairs, padded with spaces, and this lays them out in sections.
-- /atmos debug: a panel of buttons for finding faults (probe, stats, debug view, trace, benchmark), and the time
-- of day.
-- Every action can be put on a key in Key Bindings > ComfyAtmosphere (Bindings.xml), with no key bound at first.
-- comfyatmos.dll's own keys (F11, F12, Ctrl+PageUp and the rest) are read past the game's key bindings, so they
-- are off unless the debug panel's Developer keys box is ticked (2026-10-07).

BINDING_HEADER_COMFYATMOSPHERE           = "大气氛围";
BINDING_NAME_COMFYATMOSPHERE_PROBE       = "探针（记录一帧）";
BINDING_NAME_COMFYATMOSPHERE_STATS       = "显示/隐藏统计数据";
BINDING_NAME_COMFYATMOSPHERE_DEBUG       = "显示/隐藏调试面板";
BINDING_NAME_COMFYATMOSPHERE_RELOAD      = "重新读取 comfyatmos.ini";
BINDING_NAME_COMFYATMOSPHERE_RAYS        = "阳光光束 开/关";
BINDING_NAME_COMFYATMOSPHERE_VOLUME      = "体积光 开/关";
BINDING_NAME_COMFYATMOSPHERE_BENCH       = "运行性能测试";
BINDING_NAME_COMFYATMOSPHERE_TIME_LATER  = "时刻推后";
BINDING_NAME_COMFYATMOSPHERE_TIME_EARLIER = "时刻提前";
BINDING_NAME_COMFYATMOSPHERE_DAYNIGHT    = "白天/黑夜";

-- The debug views, as kDebugViews in comfyatmos's cvars.cpp and the Debug View slider's tooltip above: keep
-- the three in the same order. The first is view 0.
local DEBUG_VIEWS = {
	"关闭",
	"体积光：仅光晕",
	"体积光：每条光线处于阳光中的比例",
	"体积光：阴影贴图",
	"体积光：所读取的深度",
	"太阳阴影：仅暗部",
	"灯光：仅光晕",
	"灯光：读取的距离",
	"灯光：仅照射在表面上的光",
	"阳光光束：遮罩",
	"阳光光束：仅光束",
	"阳光光束：云之前的天空",
	"雾：透过率（白色＝清澈）",
	"雾：仅天空对它的照明",
	"雾：薄雾聚集处（低地、水面）",
	"太阳阴影：找到的物体",
	"水面：按绘制结果叠加在下方内容上：洋红为远端切片，橙色为无贴图绘制，青色为 80 码外的地形",
	"水面：仅泡沫",
	"水面：仅湿沙",
	"水面：下方的内容（红：远处地形，蓝：后面只有天空）",
	"水面：涟漪（红、绿）与尾迹（蓝）",
	"水面：游戏自带水面（红）、其他液体（洋红）、本模组关闭",
	"水面：相对水面的高度，每 0.1 码一条等高线（绿为上方，红为下方，蓝为干格）",
	"水面：涌浪所用的坡度（暗到亮至 0.3，每 0.05 一条线）",
	"太阳阴影：暗部的来源（红为实体，绿为树叶，蓝为山丘）",
	"太阳阴影：山丘后去掉的暗部（红为实体，绿为树叶，蓝为检测处）",
	"太阳阴影：山丘检测的深度（红为山丘前的实体投射者，绿为山丘之后，蓝为山丘后的点）",
	"水面：绘制的泡沫（白）与其存在时间（红），开阔水面泡沫（蓝）",
	"太阳阴影：找到的水面（蓝：水底之上的水深，灰：无，故阴影落在深度所示之处）",
	"水面：其下方的深度（0 到 256 码，蓝到红，1、2、4、8 … 256 处各一条线；斜线为地图深度）",
	"草：弯曲（黑为静止，白为尖端；蓝为来自贴图的部分）",
	"云：造型（红），云层（蓝）",
	"水面：按来源分类的泡沫（红为岸边，绿为物体周围，蓝为尾迹，黄为开阔水面，白为水缘与涟漪）",
	"水面：略去游戏雨滴溅落；其他粒子水下为红、水上为绿",
	"太阳：各效果取用的点：黄为光照，红为阴影的太阳，蓝为另一颗月亮，白为天空自身的精灵",
	"水面：各像素的绘制来源（灰为本模组的水，黄为岸边，红为水下裸露水底，青为泡沫，绿为反光，白为非数值；同色点表示不属于本模组）",
	"水面：波浪（红为坡度，0.2 时满；绿为涌浪高度，平坦处一半，升高一码为满；蓝为白浪）",
	"水面：混合（红为倒影占比×5，绿为透到水底的部分，蓝为水下路径，10 码时为满）",
};

local PANEL_BACKDROP = {
	bgFile = "Interface\\Tooltips\\UI-Tooltip-Background",
	edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border",
	tile = true, tileSize = 16, edgeSize = 16,
	insets = { left = 4, right = 4, top = 4, bottom = 4 },
};

-- A small panel that can be dragged, with a title and a close button.
local function PanelMake(name, title, width, x, y)
	local f = CreateFrame("Frame", name, UIParent);
	f:SetWidth(width);
	f:SetHeight(100);
	f:SetPoint("TOPLEFT", UIParent, "TOPLEFT", x, y);
	f:SetBackdrop(PANEL_BACKDROP);
	f:SetBackdropColor(0, 0, 0, 0.75);
	f:SetBackdropBorderColor(0.6, 0.6, 0.6, 1);
	f:SetFrameStrata("MEDIUM");
	f:EnableMouse(true);
	f:SetMovable(true);
	f:RegisterForDrag("LeftButton");
	f:SetScript("OnDragStart", function() this:StartMoving(); end);
	f:SetScript("OnDragStop", function() this:StopMovingOrSizing(); end);
	local t = f:CreateFontString(nil, "OVERLAY", "GameFontNormal");
	t:SetPoint("TOPLEFT", f, "TOPLEFT", 12, -10);
	t:SetText(title);
	local close = CreateFrame("Button", name .. "关闭", f, "UIPanelCloseButton");
	close:SetPoint("TOPRIGHT", f, "TOPRIGHT", 0, 0);
	f:Hide();
	return f;
end

-- ---- the stats panel ------------------------------------------------------------------------------

local STATS_ROWS = 40;
local statsFrame = nil;

local function StatsParse(raw)
	local v = {};
	for k, val in string.gfind(raw, "([^;=]+)=([^;]*)") do
		v[k] = val;
	end
	return v;
end

-- The rows to show: { header } or { label, value, warn }.
local function StatsRows(v)
	local rows = {};
	local function G(k)
		return v[k] or "?";
	end
	local function Head(text)
		table.insert(rows, { text });
	end
	local function Row(label, value, warn)
		table.insert(rows, { label, value, warn });
	end

	Head("位置");
	local zone = GetRealZoneText() or "";
	local sub = GetSubZoneText() or "";
	Row("区域", (sub ~= "" and sub ~= zone) and (zone .. ", " .. sub) or zone);
	if not (WorldMapFrame and WorldMapFrame:IsVisible()) then
		SetMapToCurrentZone();
	end
	local mx, my = GetPlayerMapPosition("player");
	if mx and my and (mx > 0 or my > 0) then
		Row("地图", string.format("%.1f, %.1f", mx * 100, my * 100));
	end
	if v.pos == "1" then
		Row("世界坐标", G("x") .. ", " .. G("y") .. ", " .. G("z") .. ((v.map and v.map ~= "") and ("  (" .. v.map .. ")") or ""));
	end
	-- The DLL's indoor test (MapIndoors): the answer, and the step that decided it.
	Row("在建筑内", v["in"] == "1" and "是" or (v["in"] == "0" and "否" or "?"));
	local _, _, building, reason = string.find(G("inwhy"), "^(.-): (.*)$");
	if building then
		Row("建筑", building);
		Row("原因", reason);
	else
		Row("原因", G("inwhy"));
	end

	Head("帧");
	Row("帧率", G("fps") .. " 帧/秒");

	-- The sun three ways, in degrees (azimuth, elevation): what the sky shows (or the clock, before the sky
	-- is seen), the glided sun that the light, the rays, the water and the fog use, and the held sun the
	-- shadow maps are drawn with.
	Head("太阳");
	Row("游戏时间", G("gametime"));
	Row("实测（" .. G("sunsrc") .. ")", G("sunmaz") .. ", " .. G("sunmel"));
	Row("平滑后（光照、水面）", G("sungaz") .. ", " .. G("sungel"));
	if v.sunheld == "1" then
		Row("保持（阴影）", G("sunhaz") .. ", " .. G("sunhel"));
		local ago = tonumber(v.sunstepago) or -1;
		Row("阴影步进", G("sunsteps") .. "（过去一秒内），最近 " ..
			(ago >= 0 and string.format("%.1f 秒前", ago) or "从未") .. "  （步长 " .. G("sunstep") .. " 度）",
			(tonumber(v.sunsteps) or 0) > 0);
	else
		Row("保持（阴影）", "尚未绘制");
	end

	Head("阴影投射者");
	Row("保持", G("held") .. "  （" .. G("models") .. " 个模型，" .. G("fixed") .. " 座建筑）");
	Row("移动", G("moving"));
	Row("绘入贴图", G("drawn"));
	Row("记录一帧", G("rec") .. " / " .. G("seen") .. " 次绘制");
	Row("一帧内被拒", "关闭深度写入 " .. G("zw") .. "，混合 " .. G("blend") .. "，动态 " .. G("dyn"));

	Head("上一秒");
	Row("加入", G("added"));
	Row("丢弃", G("dropped") .. "  （过期 " .. G("dage") .. "，视野内 " .. G("dview") .. "，被覆盖 " .. G("dover") .. ")");

	Head("你周围 40 码内");
	Row("加入", G("nadd"));
	Row("丢弃", G("ndrop"), (tonumber(v.ndrop) or 0) > 0);
	if v.nwhy and v.nwhy ~= "" then
		Row("原因", v.nwhy);
	end
	Row("拒绝（地图文件）", G("nref"));

	Head("雾");
	if v.fog == "1" then
		Row("浓度", G("fogd") .. " 每码  （×" .. G("morning") .. " 于此时段）");
		local ground = G("ground");
		if (tonumber(v.notile) or 0) > 0 then
			ground = ground .. "  （" .. v.notile .. " 个无图块的格子）";
		end
		Row("地面", ground);
		Row("湿润格", G("wet"));
		Row("斑块", v.patches == "1" and "开" or "关");
	else
		Row("雾", v.fog and "关" or "?");
	end
	return rows;
end

local function StatsBuild()
	local f = PanelMake("ComfyAtmosphereStats", "大气统计", 420, 20, -120);
	f.labels, f.values = {}, {};
	for i = 1, STATS_ROWS do
		local label = f:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall");
		label:SetPoint("TOPLEFT", f, "TOPLEFT", 14, -26 - (i - 1) * 13);
		label:SetJustifyH("LEFT");
		local value = f:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall");
		value:SetPoint("TOPLEFT", f, "TOPLEFT", 140, -26 - (i - 1) * 13);
		value:SetWidth(270);
		value:SetJustifyH("LEFT");
		f.labels[i], f.values[i] = label, value;
	end
	local wait = 0;
	f:SetScript("OnUpdate", function()
		wait = wait - arg1;
		if wait > 0 then
			return;
		end
		wait = 0.25;
		local raw = string.gsub(GetCVar("comfyStats") or "", "%s+$", "");
		local rows;
		if raw == "" then
			rows = { { "正在等待 comfyatmos.dll（一秒）..." } };
		else
			rows = StatsRows(StatsParse(raw));
		end
		local n = table.getn(rows);
		for i = 1, STATS_ROWS do
			local r = rows[i];
			local label, value = this.labels[i], this.values[i];
			if not r or i > n then
				label:SetText("");
				value:SetText("");
			elseif r[2] == nil then
				label:SetText(r[1]);
				label:SetTextColor(1, 0.82, 0);          -- a section: gold
				value:SetText("");
			else
				label:SetText(r[1]);
				label:SetTextColor(0.7, 0.7, 0.7);
				value:SetText(r[2]);
				if r[3] then
					value:SetTextColor(1, 0.5, 0.25);    -- worth a look: orange
				else
					value:SetTextColor(1, 1, 1);
				end
			end
		end
		this:SetHeight(26 + math.min(n, STATS_ROWS) * 13 + 12);
	end);
	return f;
end

function ComfyAtmosphere_StatsToggle()
	if not HasCVar("comfyStats") then
		Say("此 comfyatmos.dll 没有统计数据。");
		return;
	end
	if not statsFrame then
		statsFrame = StatsBuild();
	end
	if statsFrame:IsShown() then
		statsFrame:Hide();
	else
		-- The DLL writes into the CVar's own string, so it must hold 1000 characters (kStatsLen in cvars.cpp). The game saves it in
		-- Config.wtf, and at the next start it came back empty, with no room: it is set again here.
		SetCVar("comfyStats", string.rep(" ", 1000));
		statsFrame:Show();
	end
end

function ComfyAtmosphere_Command(command)
	SlashCmdList["COMFYATMOS"](command);
end

-- ---- the debug panel ------------------------------------------------------------------------------

local debugFrame = nil;
local traceOn = false;

function ComfyAtmosphere_Probe()
	SlashCmdList["COMFYATMOS"]("probe");
end

local function DebugButton(f, name, text, width, x, y, onClick)
	local b = CreateFrame("Button", "ComfyAtmosphereDebug" .. name, f, "UIPanelButtonTemplate");
	b:SetWidth(width);
	b:SetHeight(22);
	b:SetPoint("TOPLEFT", f, "TOPLEFT", x, y);
	b:SetText(text);
	b:SetScript("OnClick", onClick);
	return b;
end

local function DebugViewNow()
	local v = tonumber(GetCVar("comfyDebugView") or "0") or 0;
	return math.max(0, math.min(v, table.getn(DEBUG_VIEWS) - 1));
end

local function DebugRefresh()
	if not debugFrame then
		return;
	end
	local v = DebugViewNow();
	debugFrame.view:SetText("视图 " .. v .. "：" .. DEBUG_VIEWS[v + 1]);
	ComfyAtmosphereDebugTrace:SetText(traceOn and "跟踪：开" or "跟踪：关");

	if HasCVar("comfyHotkeys") then
		ComfyAtmosphereDebugHotkeys:SetChecked(GetCVar("comfyHotkeys") == "1");
	end
end

local function DebugViewStep(step)
	local count = table.getn(DEBUG_VIEWS);
	SetCVar("comfyDebugView", math.mod(DebugViewNow() + step + count, count));
	DebugRefresh();
end

local function DebugBuild()
	local f = PanelMake("ComfyAtmosphereDebug", "大气调试", 300, 400, -120);
	DebugButton(f, "Probe", "探针", 132, 12, -30, function() ComfyAtmosphere_Probe(); end);
	DebugButton(f, "Stats", "统计", 132, 152, -30, function() ComfyAtmosphere_StatsToggle(); end);
	DebugButton(f, "Bench", "性能测试", 132, 12, -56, function() SlashCmdList["COMFYATMOS"]("bench"); end);
	DebugButton(f, "Trace", "跟踪：关", 132, 152, -56, function()
		-- The next probe also traces 180 frames, line by line. The game runs slowly while it does.
		traceOn = not traceOn;
		SlashCmdList["COMFYATMOS"]("general.trace " .. (traceOn and "1" or "0"));
		DebugRefresh();
	end);
	local heading = f:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall");
	heading:SetPoint("TOPLEFT", f, "TOPLEFT", 14, -88);
	heading:SetText("调试视图");
	DebugButton(f, "Prev", "<", 30, 12, -102, function() DebugViewStep(-1); end);
	DebugButton(f, "Next", ">", 30, 254, -102, function() DebugViewStep(1); end);
	local view = f:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall");
	view:SetPoint("TOPLEFT", f, "TOPLEFT", 48, -102);
	view:SetWidth(200);
	view:SetHeight(22);
	view:SetJustifyH("CENTER");
	f.view = view;

	-- comfyatmos.dll's own keys, read past the game's key bindings ([general] hotkeys). A control CVar, so the
	-- game keeps it in Config.wtf.
	local hotkeys = CreateFrame("CheckButton", "ComfyAtmosphereDebugHotkeys", f, "UICheckButtonTemplate");
	hotkeys:SetPoint("TOPLEFT", f, "TOPLEFT", 10, -134);
	hotkeys:SetWidth(24);
	hotkeys:SetHeight(24);
	ComfyAtmosphereDebugHotkeysText:SetText("开发者按键（F11、F12、Ctrl+PageUp）");
	hotkeys:SetScript("OnClick", function()
		if not HasCVar("comfyHotkeys") then
			Say("此 comfyatmos.dll 没有开发者按键开关：其按键始终开启。");
			return;
		end
		SetCVar("comfyHotkeys", this:GetChecked() and "1" or "0");
	end);
	f:SetHeight(170);

	local wait = 0;
	f:SetScript("OnUpdate", function()
		wait = wait - arg1;
		if wait > 0 then
			return;
		end
		wait = 0.1;
		DebugRefresh();
	end);
	return f;
end

function ComfyAtmosphere_DebugToggle()
	if not DllLoaded() then
		Say("comfyatmos.dll 未加载。");
		return;
	end
	if not debugFrame then
		debugFrame = DebugBuild();
	end
	if debugFrame:IsShown() then
		debugFrame:Hide();
	else
		debugFrame:Show();
		DebugRefresh();
	end
end

SlashCmdList["COMFYATMOS"] = function(msg)
	local command = string.lower((string.gsub(msg or "", "^%s*(.-)%s*$", "%1")));
	-- /atmos alone opens the settings window, as /atmos options does (2026-10-14, the owner); /atmos help lists the
	-- commands.
	if command == "" or command == "options" then
		WindowToggle();
		return;
	end
	if command == "stats" then
		ComfyAtmosphere_StatsToggle();
		return;
	end
	if command == "debug" then
		ComfyAtmosphere_DebugToggle();
		return;
	end
	if command == "help" then
		Say("/atmos：设置窗口。 /atmos debug：排错按钮。 /atmos stats：屏幕上的数据。");
	end
	if not HasCVar("comfyTune") then
		Say("此 comfyatmos.dll 不支持 /atmos。需要 2026-09-29 或更新的版本。");
		return;
	end
	if tuneWaiting then
		table.insert(tuneQueue, msg or "");
		return;
	end
	TuneSend(msg);
end;

-- The round shadow the game draws under each character and creature. The CVar shadowLOD ("Unit shadow
-- LOD", default 1) turns it off at 0; showShadow, which looks like the switch, is a console command that
-- does not (both measured 2026-09-29). It is off while the sun shadows draw, which is while Volumetric
-- Light and Sun Shadows are both ticked, and at the game's default otherwise.
--
-- At logout it goes back to the default, so the client does not save the 0 to Config.wtf: with the mod
-- removed, the round shadow comes back. VARIABLES_LOADED turns it off again at the next login.
local unitShadowOff = nil;

local function SyncUnitShadow(logout)
	local off = not logout and GetCVar("comfyVolume") == "1" and HasCVar("comfySunShadows")
		and GetCVar("comfySunShadows") == "1"
		and (not HasCVar("comfySunShadowsUnits") or GetCVar("comfySunShadowsUnits") == "1")
		and (not HasCVar("comfyAtmosphere") or GetCVar("comfyAtmosphere") == "1");
	if off == unitShadowOff then
		return;
	end
	unitShadowOff = off;
	SetCVar("shadowLOD", off and "0" or GetCVarDefault("shadowLOD"));
end

local syncFrame = CreateFrame("Frame");
syncFrame:Hide();
local syncWait = 0;
syncFrame:SetScript("OnUpdate", function()
	syncWait = syncWait - arg1;
	if syncWait > 0 then
		return;
	end
	syncWait = 0.5;
	SyncUnitShadow(false);
end);

-- The minimap button (2026-10-17, the owner). Left-click opens the settings window, as /atmos does.
-- Right-click opens a menu: the settings window, the debug panel, the stats and the probe. Drag moves
-- the button around the minimap's edge, and ComfyAtmosphereDB.minimapAngle keeps the place, in degrees
-- from the right, counter-clockwise. The button is made only when the DLL is loaded, as the page is.
local MINIMAP_RADIUS = 80;
local minimapButton = nil;

local function MinimapButtonPlace()
	local angle = math.rad(ComfyAtmosphereDB.minimapAngle);
	minimapButton:ClearAllPoints();
	minimapButton:SetPoint("CENTER", Minimap, "CENTER",
		MINIMAP_RADIUS * math.cos(angle), MINIMAP_RADIUS * math.sin(angle));
end

local function MinimapMenuInit()
	local entries = {
		{ "设置", WindowToggle, window and window:IsShown() },
		{ "调试", ComfyAtmosphere_DebugToggle, debugFrame and debugFrame:IsShown() },
		{ "统计", ComfyAtmosphere_StatsToggle, statsFrame and statsFrame:IsShown() },
		{ "探针", ComfyAtmosphere_Probe },
	};
	-- Every row keeps the room for a tick, Probe and the title too: the client moves the text of a row
	-- with notCheckable 27 pixels to the left, out of line with the others.
	local info = UIDropDownMenu_CreateInfo();
	info.text = "大气氛围";
	info.isTitle = 1;
	UIDropDownMenu_AddButton(info);
	for _, entry in ipairs(entries) do
		info = UIDropDownMenu_CreateInfo();
		info.text = entry[1];
		info.func = entry[2];
		info.checked = entry[3] and 1 or nil;
		UIDropDownMenu_AddButton(info);
	end
end

local function MinimapButtonBuild()
	if minimapButton then
		return;
	end
	if not ComfyAtmosphereDB then
		ComfyAtmosphereDB = {};
	end
	if not ComfyAtmosphereDB.minimapAngle then
		ComfyAtmosphereDB.minimapAngle = 200;
	end

	local b = CreateFrame("Button", "ComfyAtmosphereMinimapButton", Minimap);
	minimapButton = b;
	b:SetWidth(31);
	b:SetHeight(31);
	b:SetFrameStrata("MEDIUM");
	b:SetFrameLevel(8);
	b:SetHighlightTexture("Interface\\Minimap\\UI-Minimap-ZoomButton-Highlight");
	local icon = b:CreateTexture(nil, "BACKGROUND");
	icon:SetTexture("Interface\\Icons\\Spell_Nature_MoonGlow");
	icon:SetWidth(20);
	icon:SetHeight(20);
	icon:SetPoint("TOPLEFT", b, "TOPLEFT", 7, -5);
	local border = b:CreateTexture(nil, "OVERLAY");
	border:SetTexture("Interface\\Minimap\\MiniMap-TrackingBorder");
	border:SetWidth(53);
	border:SetHeight(53);
	border:SetPoint("TOPLEFT", b, "TOPLEFT", 0, 0);

	local menu = CreateFrame("Frame", "ComfyAtmosphereMinimapMenu", UIParent, "UIDropDownMenuTemplate");
	UIDropDownMenu_Initialize(menu, MinimapMenuInit, "MENU");

	b:RegisterForClicks("LeftButtonUp", "RightButtonUp");
	b:RegisterForDrag("LeftButton");
	b:SetScript("OnClick", function()
		GameTooltip:Hide();
		if arg1 == "RightButton" then
			ToggleDropDownMenu(1, nil, menu, "cursor");
		else
			CloseDropDownMenus();
			WindowToggle();
		end
	end);
	b:SetScript("OnDragStart", function()
		GameTooltip:Hide();
		this:SetScript("OnUpdate", function()
			local mx, my = Minimap:GetCenter();
			local px, py = GetCursorPosition();
			local scale = Minimap:GetEffectiveScale();
			ComfyAtmosphereDB.minimapAngle = math.deg(math.atan2(py / scale - my, px / scale - mx));
			MinimapButtonPlace();
		end);
	end);
	b:SetScript("OnDragStop", function()
		this:SetScript("OnUpdate", nil);
	end);
	b:SetScript("OnEnter", function()
		GameTooltip:SetOwner(this, "ANCHOR_LEFT");
		GameTooltip:SetText("大气氛围", 1, 1, 1);
		GameTooltip:AddLine("左键：设置", NORMAL_FONT_COLOR.r, NORMAL_FONT_COLOR.g, NORMAL_FONT_COLOR.b);
		GameTooltip:AddLine("右键：设置、调试、统计、探针",
			NORMAL_FONT_COLOR.r, NORMAL_FONT_COLOR.g, NORMAL_FONT_COLOR.b);
		GameTooltip:AddLine("拖动：移动", NORMAL_FONT_COLOR.r, NORMAL_FONT_COLOR.g, NORMAL_FONT_COLOR.b);
		GameTooltip:Show();
	end);
	b:SetScript("OnLeave", function() GameTooltip:Hide(); end);

	MinimapButtonPlace();
end

-- 技能光照 (spelllight v10): tell comfyatmos.dll which spell the local player is casting or channeling, through
-- the CVar comfyCast. The DLL logs each change ("spelllight: cast state -> ... (comfyCast '...')") and uses
-- the name to tell apart spells that share one hand texture (fire hand: Fireball / Pyroblast / Soul Fire;
-- shockwave10: Shadow Bolt / Frostbolt) and the shared beams. SPELLCAST_START: arg1 = spell name.
-- v10: this client's SPELLCAST_CHANNEL_START arg2 is the generic "正在引导" (not the spell's name), so a
-- channel sends the class instead: "channel:warlock" for a warlock channeling at an enemy (the DLL tells
-- Drain Life / Drain Soul / Drain Mana apart by the beam's texture), a friendly target for a warlock is
-- Health Funnel, and a priest's Mind Flay / a mage's Arcane Missiles are named directly; every other
-- channel is "channel:other". A channel keeps its name through a SPELLCAST_STOP and is only cleared by
-- SPELLCAST_CHANNEL_STOP / the other stop events.
--
-- v21 (2027-01-03): the light no longer waits for the server's SPELLCAST_START: on a high-latency server
-- that event arrives one round trip after the key press, so the glow trailed the cast. comfyCast is now
-- also written at the press itself, by wrapping the three Lua entry points this client's cast paths go
-- through (checked in patch.MPQ's FrameXML):
--   UseAction(slot, ...)          action bar keys (Bindings.xml -> ActionButtonUp -> UseAction), action
--                                 bar clicks (ActionBarFrame.xml OnClick -> UseAction), macros /use
--   CastSpellByName(name, ...)    macros /cast and the /cast chat command (ChatFrame.lua SlashCmdList)
--   CastSpell(id, bookType)       spellbook / pet spell buttons (SpellBookFrame.lua SpellButton_OnClick)
-- The spell name of an action slot is read from a hidden GameTooltip (GameTooltip:SetAction, the call the
-- action button's own tooltip uses); a macro slot's tooltip shows the macro name, but the macro's /cast
-- then calls CastSpellByName in the same press, so the nested call names the real spell and the wrapper's
-- tooltip name is dropped (castSerial). A press that only enters "click a target" mode (SpellIsTargeting)
-- has not cast anything yet and is left to the event. A name is also stripped of a rank suffix
-- ("Fireball(Rank 1)", "火球术(等级 1)") because the DLL knows the bare spell name.
-- The events stay and now confirm or correct the local guess: SPELLCAST_START / CHANNEL_START replace it
-- with the server's (a warlock channel becomes channel:warlock as before), STOP / FAILED / INTERRUPTED /
-- CHANNEL_STOP clear it. A STOP within 0.3 s of a guess is the previous cast's late STOP and is ignored
-- while the guess waits. A guess no event has confirmed within 3 s (a cast the client refused before
-- sending anything) is cleared by the frame's OnUpdate. The brief light of a failed cast is intended: the
-- owner wants it to show that the spell could not be cast.
local castFrame = CreateFrame("Frame");
local castChanneling = false;
local castSerial = 0;            -- bumped by every local guess: a nested cast call inside a wrapper wins
local castLocalPending = false;  -- a local guess no server event has confirmed or cleared yet
local castLocalAge = 0;
local function CastNameFromArgs(a, b)
	if type(a) == "string" and a ~= "" then
		return a;
	end
	if type(b) == "string" then
		return b;
	end
	return "";
end
-- v10: the player's class by its localized name (1.12's UnitClass returns the localized name only).
local function PlayerClassIs(names)
	local cls = UnitClass("player");
	if type(cls) ~= "string" then
		return false;
	end
	for _, n in ipairs(names) do
		if cls == n then
			return true;
		end
	end
	return false;
end
local function ChannelCastName()
	if PlayerClassIs({ "Warlock", "术士", "術士", "Hexenmeister", "Démoniste", "Brujo", "Чернокнижник", "흑마법사" }) then
		if UnitExists("target") and UnitIsFriend("player", "target") then
			return "Health Funnel";
		end
		return "channel:warlock";
	end
	if PlayerClassIs({ "Priest", "牧师", "牧師", "Priester", "Prêtre", "Sacerdote", "Жрец", "사제" }) then
		return "Mind Flay";
	end
	if PlayerClassIs({ "Mage", "法师", "法師", "Magier", "Mago", "Маг", "마법사" }) then
		return "Arcane Missiles";
	end
	return "channel:other";
end
-- v21: "Fireball(Rank 1)" / "火球术(等级 1)" / "火球术（等级 1）" -> the bare spell name the DLL matches.
local function NormalizeCastName(name)
	if type(name) ~= "string" then
		return nil;
	end
	local cut = string.find(name, "(", 1, true);
	if cut then
		name = string.sub(name, 1, cut - 1);
	end
	cut = string.find(name, "\239\188\136", 1, true);   -- the full-width "（" (UTF-8 EF BC 88)
	if cut then
		name = string.sub(name, 1, cut - 1);
	end
	name = string.gsub(name, "^%s*(.-)%s*$", "%1");
	if name == "" then
		return nil;
	end
	return name;
end
-- v22 (2027-01-03, diagnostic): stage markers for the key-press path. Each goes into the CVar comfyCastProbe
-- and is flushed one a frame by castFrame's OnUpdate (the DLL reads a CVar once a frame); comfyatmos.dll logs
-- each change with the wall clock ("--- cast probe: ... --- (at HH:MM:SS.mmm)"). No effect on comfyCast.
local castProbeQueue = {};
local castProbeSeq = 0;
local castProbeHooksLogged = false;
local function CastProbe(msg)
	if not HasCVar("comfyCastProbe") then
		return;
	end
	table.insert(castProbeQueue, msg);
end
-- v21: the spell (or macro / item) name of an action slot, from a hidden GameTooltip of our own.
-- v23 (2027-01-03, diagnostic): the v22 probe showed the wrapper IS called at the press (use:2:nil:nil) but the
-- scan returns nil, so each step of the scan now reports: frame creation, SetAction's result, TextLeft1.
local castScan = nil;
local function CastScanActionName(slot)
	if type(slot) ~= "number" or slot < 1 then
		CastProbe("scan:badslot:" .. tostring(slot));
		return nil;
	end
	if not castScan then
		local okc, res = pcall(CreateFrame, "GameTooltip", "ComfyCastScanTooltip", nil, "GameTooltipTemplate");
		if okc then
			castScan = res;
		end
		CastProbe("scan:new:" .. tostring(okc) .. ":" .. tostring(castScan) .. ":" .. (okc and "" or string.sub(tostring(res), 1, 40)));
		if not castScan then
			return nil;
		end
	end
	castScan:SetOwner(WorldFrame, "ANCHOR_NONE");
	if castScan.ClearLines then
		castScan:ClearLines();
	end
	-- v24 (2027-01-03): the client's own CastLib scans an action slot the same way and ignores SetAction's
	-- return value, so read TextLeft1 even when SetAction returned nil (it did in the v23 test: scan:set:2:nil).
	local setOk = castScan:SetAction(slot);
	local text = getglobal("ComfyCastScanTooltipTextLeft1");
	local raw = text and text:GetText();
	CastProbe("scan:set:" .. tostring(slot) .. ":" .. tostring(setOk) .. ":" .. tostring(text ~= nil) .. ":" .. tostring(raw));
	castScan:Hide();
	local norm = NormalizeCastName(raw);
	CastProbe("scan:norm:" .. tostring(norm));
	return norm;
end
-- v21: write the guessed name now; the events below confirm or clear it.
local function SetCastLocal(name)
	if not name then
		return;
	end
	if not HasCVar("comfyCast") then
		return;
	end
	castSerial = castSerial + 1;
	castLocalPending = true;
	castLocalAge = 0;
	SetCVar("comfyCast", name);
end
-- v21: a press that only put the client into "click a target" mode is not a cast yet.
local function CastIsTargeting()
	return SpellIsTargeting and SpellIsTargeting();
end
-- v21: the press hooks. They run before the client's own Lua paths, which resolve these globals at call time.
local castOriginalUseAction = UseAction;
local castOriginalCastSpellByName = CastSpellByName;
local castOriginalCastSpell = CastSpell;
local castUseActionWrapper = function(slot, ...)
	local ok, name = pcall(CastScanActionName, slot);
	if not ok then
		CastProbe("use-err:" .. string.sub(tostring(name), 1, 40));
		name = nil;
	end
	CastProbe("use:" .. tostring(slot) .. ":" .. tostring(name) .. ":" .. tostring(CastIsTargeting()));
	local serial = castSerial;
	castOriginalUseAction(slot, ...);
	CastProbe("use-after:" .. tostring(castSerial) .. ":" .. tostring(serial));
	if name and castSerial == serial and not CastIsTargeting() then
		SetCastLocal(name);
		CastProbe("use-set:" .. tostring(name));
	end
end
UseAction = castUseActionWrapper;
local castCastSpellByNameWrapper = function(name, ...)
	CastProbe("csbn:" .. tostring(name));
	castOriginalCastSpellByName(name, ...);
	if not CastIsTargeting() then
		SetCastLocal(NormalizeCastName(name));
		CastProbe("csbn-set:" .. tostring(NormalizeCastName(name)));
	end
end
CastSpellByName = castCastSpellByNameWrapper;
local castCastSpellWrapper = function(id, bookType, ...)
	local name = nil;
	if type(id) == "number" then
		local ok, spellName = pcall(GetSpellName, id, bookType or "spell");
		if ok then
			name = NormalizeCastName(spellName);
		end
	end
	CastProbe("cs:" .. tostring(id) .. ":" .. tostring(name));
	castOriginalCastSpell(id, bookType, ...);
	if name and not CastIsTargeting() then
		SetCastLocal(name);
		CastProbe("cs-set:" .. tostring(name));
	end
end
CastSpell = castCastSpellWrapper;
castFrame:RegisterEvent("SPELLCAST_START");
castFrame:RegisterEvent("SPELLCAST_STOP");
castFrame:RegisterEvent("SPELLCAST_FAILED");
castFrame:RegisterEvent("SPELLCAST_INTERRUPTED");
castFrame:RegisterEvent("SPELLCAST_CHANNEL_START");
castFrame:RegisterEvent("SPELLCAST_CHANNEL_STOP");
castFrame:SetScript("OnEvent", function()
	if not HasCVar("comfyCast") then
		return;
	end
	if event == "SPELLCAST_START" then
		castChanneling = false;
		castLocalPending = false;
		SetCVar("comfyCast", CastNameFromArgs(arg1, arg2));
	elseif event == "SPELLCAST_CHANNEL_START" then
		castChanneling = true;
		castLocalPending = false;
		SetCVar("comfyCast", ChannelCastName());
	elseif event == "SPELLCAST_STOP" then
		if not castChanneling and not (castLocalPending and castLocalAge < 0.3) then
			castLocalPending = false;
			SetCVar("comfyCast", "");
		end
	elseif event == "SPELLCAST_CHANNEL_STOP" then
		castChanneling = false;
		castLocalPending = false;
		SetCVar("comfyCast", "");
	else
		castChanneling = false;
		castLocalPending = false;
		SetCVar("comfyCast", "");
	end
end);
castFrame:SetScript("OnUpdate", function()
	-- v22 (diagnostic): flush one stage marker a frame, and once (after every addon has loaded) record
	-- whether the three wrappers are still the client's globals.
	if table.getn(castProbeQueue) > 0 then
		local msg = table.remove(castProbeQueue, 1);
		castProbeSeq = castProbeSeq + 1;
		if HasCVar("comfyCastProbe") then
			SetCVar("comfyCastProbe", msg .. " #" .. castProbeSeq);
		end
	elseif not castProbeHooksLogged then
		castProbeHooksLogged = true;
		CastProbe("hooks:" .. tostring(UseAction == castUseActionWrapper) .. ":" .. tostring(CastSpellByName == castCastSpellByNameWrapper) .. ":" .. tostring(CastSpell == castCastSpellWrapper));
	end
	if not castLocalPending then
		return;
	end
	castLocalAge = castLocalAge + arg1;
	if castLocalAge > 3.0 then
		castLocalPending = false;
		if HasCVar("comfyCast") then
			SetCVar("comfyCast", "");
		end
	end
end);

local frame = CreateFrame("Frame");
frame:RegisterEvent("VARIABLES_LOADED");
frame:RegisterEvent("PLAYER_LOGOUT");
frame:SetScript("OnEvent", function()
	if not DllLoaded() then
		return;
	end
	if event == "PLAYER_LOGOUT" then
		syncFrame:Hide();
		SyncUnitShadow(true);
		if HasCVar("comfyTimeSet") then
			SetCVar("comfyTimeSet", "");
		end
		return;
	end
	if not AddControls() then
		DEFAULT_CHAT_FRAME:AddMessage(
			"|cff88cc88comfyatmosphere|r: 本客户端的设置面板没有对应页面。"
			.. "请输入 /atmos 打开设置。");
	end
	MinimapButtonBuild();
	syncFrame:Show();
end);
