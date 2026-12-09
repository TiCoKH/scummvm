MODULE := engines/wizardry

MODULE_OBJS = \
	wizardry.o \
	console.o \
	dialogs.o \
	events.o \
	messages.o \
	metaengine.o \
	profile.o \
	data/globals.o \
	data/message_data.o \
	data/format/dragon_format.o \
	data/format/message_format.o \
	data/format/new_age_format.o \
	data/format/pascal_format.o \
	data/format/saga_format.o \
	data/format/scenario_format.o \
	game/battle.o \
	game/block_battle.o \
	game/block_chest.o \
	game/block_camp_spells.o \
	game/block_maze.o \
	game/block_meeting.o \
	game/block_spells.o \
	game/block_text.o \
	game/block_walk.o \
	game/camp_spells.o \
	game/character.o \
	game/equip.o \
	game/inn.o \
	game/items.o \
	game/maze.o \
	game/message_lines.o \
	game/monsters.o \
	game/museum.o \
	game/party.o \
	game/random.o \
	game/rules.o \
	game/shop.o \
	game/specials.o \
	game/spells.o \
	game/temple.o \
	game/training.o \
	game/transfer.o \
	game/treasure.o \
	game/werdna.o \
	game/werdna_battle.o \
	game/werdna_save.o \
	resources/tile_image.o \
	resources/charset.o \
	resources/dump.o \
	resources/files.o \
	resources/mtm_file.o \
	resources/picture_file.o \
	resources/psx_picture.o \
	resources/release_reader.o \
	resources/release_reader_ibm.o \
	resources/release_reader_new_age.o \
	resources/release_reader_pc98.o \
	resources/release_reader_saga.o \
	resources/scenario_file.o \
	resources/title_image.o \
	gfx/tile_renderer.o \
	gfx/wide_font.o \
	gfx/psx_font.o \
	gfx/tile_screen.o \
	gfx/text_window.o \
	views/tile_view.o \
	views/gallery.o \
	views/saga_museum.o \
	views/saga_title.o \
	views/title.o \
	views/werdna_start.o \
	views/maze/battle_view.o \
	views/maze/block_battle_view.o \
	views/maze/block_ending_view.o \
	views/maze/block_maze_view.o \
	views/maze/block_meeting_view.o \
	views/maze/camp_view.o \
	views/maze/map_view.o \
	views/maze/maze_view.o \
	views/maze/werdna_maze_view.o \
	views/maze/rewards_view.o \
	views/maze/werdna_battle_view.o \
	views/town/castle.o \
	views/town/edge.o \
	views/town/equip.o \
	views/town/inn.o \
	views/town/sheet.o \
	views/town/shop.o \
	views/town/spell_books.o \
	views/town/tavern.o \
	views/town/temple.o \
	views/town/training.o \
	views/town/utilities.o \
	views/town/town_view.o \
	ui/automap.o \
	ui/block_view_drawer.o \
	ui/maze_view.o \
	ui/data_pages.o \
	ui/menu.o \
	ui/battle_pictures.o \
	ui/battle_screens.o \
	ui/maze_screens.o \
	ui/screens.o \
	ui/sheet_screens.o \
	ui/title_screens.o \
	ui/town_screens.o

# This module can be built as a plugin
ifeq ($(ENABLE_WIZARDRY), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
