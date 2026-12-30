#include "features/recipe_menu_icons/recipe_menu_icons.h"

#include "nvse/nvse_minimal.h"

#include "config/settings.h"
#include "engine/player.h"
#include "engine/tiles.h"
#include "utils/log.h"
#include "utils/memory.h"

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string_view>
#include <vector>

namespace sef::recipe_menu_icons {

	namespace {

		// List script to set icons of recipe menu list.
		struct ListScript {
			// Source text of list script. Null after a failed compile
			const char* sourceText;

			// Compiled list script. Null until first use
			void* script;
		};

		// List scripts calling script files of ySI Recipe Menu Support.
		// Recipe list script passes id of recipe menu.

		// Thread: Main
		ListScript g_recipeListScript = {
			"begin function {}\n"
			"\tCall (CompileScript \"Recipe Menu ySI/SortRecipeList.gek\") 1077\n"
			"end\n",
			nullptr
		};

		// Thread: Main
		ListScript g_ingredientListScript = {
			"begin function {}\n"
			"\tCall (CompileScript \"Recipe Menu ySI/SortIngredientList.gek\")\n"
			"end\n",
			nullptr
		};

		// Thread: Main
		const NVSEScriptInterface* g_scriptInterface = nullptr;

		// Interface idle call addresses in main loop, for single and multiple hardware threads.
		constexpr std::uintptr_t kInterfaceIdleCallAddresses[] = { 0x86EB36, 0x86ECBA };

		// Previous targets of interface idle calls.
		//
		// Thread: Main
		std::uintptr_t g_previousInterfaceIdle[std::size(kInterfaceIdleCallAddresses)] = {};

		// Returns true if icon is empty, without image.
		//
		// Thread: Main
		bool IsIconEmpty(void* icon) {
			// Fallback image name of engine for tile without image.
			constexpr std::string_view kEngineFallbackImage = "Interface\\Shared\\empty.dds";

			// If icon has texture atlas, icon is already set to blank and does not count as empty.
			if (engine::GetTileString(icon, engine::kTraitTextureAtlas)) {
				return false;
			}

			const char* fileName = engine::GetTileString(icon, engine::kTraitFilename);
			const bool isEmptyFileName = !fileName || !*fileName;
			
			return isEmptyFileName || fileName == kEngineFallbackImage;
		}

		// Sets blank icon from shared interface atlas.
		//
		// Thread: Main
		void SetBlankIcon(void* icon) {
			// Texture atlas is required, otherwise engine draws whole sprite sheet instead of blank image.
			// Tile only refreshes if filename changes after atlas and differs from fallback image.
			engine::SetTileString(icon, engine::kTraitTextureAtlas, "Interface\\InterfaceShared.tai");
			engine::SetTileString(icon, engine::kTraitFilename, "empty.dds");
		}

		// Runs list script and compiles list script on first use. Returns false on failure.
		//
		// Thread: Main
		bool RunListScript(ListScript& listScript) {
			if (!listScript.script && listScript.sourceText) {
				listScript.script = g_scriptInterface->CompileScript(listScript.sourceText);

				// Source text is cleared to compile only once, as failed compile would fail again.
				listScript.sourceText = nullptr;
			}

			if (!listScript.script) {
				return false;
			}

			return g_scriptInterface->CallFunctionAlt(listScript.script, engine::GetPlayer(), 0);
		}

		// Updates icons of list if list has empty icons.
		//
		// Thread: Main
		void UpdateIconsOfList(void* list, ListScript& listScript, const char* listName) {
			std::vector<void*> emptyIcons;

			for (void* entry : engine::GetChildTiles(list)) {
				void* icon = engine::FindTileByName(entry, "ySIImage");

				if (icon && IsIconEmpty(icon)) {
					emptyIcons.push_back(icon);
				}
			}

			if (emptyIcons.empty()) {
				return;
			}

			if (!RunListScript(listScript)) {
				MLOG("Recipe Menu Icons: %s Script Failed", listName);
			}

			std::size_t numberOfBlankIcons = 0;

			// If list script left icon empty, set blank icon.
			for (void* icon : emptyIcons) {
				if (IsIconEmpty(icon)) {
					SetBlankIcon(icon);
					numberOfBlankIcons++;
				}
			}

			MLOG("Recipe Menu Icons: %s Updated, Entries: %zu, Blank: %zu", listName, emptyIcons.size(), numberOfBlankIcons);
		}

		// Updates recipe menu icons of recipe list and ingredient list.
		//
		// Thread: Main
		void UpdateRecipeMenuIcons() {
			constexpr std::uintptr_t kRecipeMenuAddress = 0x11D8E90;
			constexpr std::uintptr_t kRecipeListOffset = 0x34;
			constexpr std::uintptr_t kIngredientListOffset = 0x40;

			void* recipeMenu = mem::Global<void*>(kRecipeMenuAddress);

			if (!recipeMenu) {
				return;
			}

			if (void* recipeList = mem::Field<void*>(recipeMenu, kRecipeListOffset)) {
				UpdateIconsOfList(recipeList, g_recipeListScript, "Recipe List");
			}

			if (void* ingredientList = mem::Field<void*>(recipeMenu, kIngredientListOffset)) {
				UpdateIconsOfList(ingredientList, g_ingredientListScript, "Ingredient List");
			}
		}

		// Runs interface idle and updates recipe menu icons.
		//
		// Thread: Main
		template <std::size_t callIndex>
		void __fastcall RunInterfaceIdle(void* main) {
			using InterfaceIdleFunction = void(__thiscall*)(void*);

			reinterpret_cast<InterfaceIdleFunction>(g_previousInterfaceIdle[callIndex])(main);

			// Icons are updated between list rebuild in interface idle and frame draw.
			UpdateRecipeMenuIcons();
		}

	}

	// Installs hooks to update recipe menu icons before drawing. Returns false if a hook could not be installed.
	//
	// Thread: Main
	bool InstallRecipeMenuIconsFeature(const NVSEScriptInterface* scriptInterface) {
		if (!config::Get().recipeMenu.updateIconsBeforeDraw) {
			MLOG("Recipe Menu Icons: Disabled.");
			return true;
		}

		if (!scriptInterface) {
			MLOG("Recipe Menu Icons: Failed, no script interface.");

			return false;
		}

		g_scriptInterface = scriptInterface;

		g_previousInterfaceIdle[0] = mem::RedirectCall(kInterfaceIdleCallAddresses[0], reinterpret_cast<void*>(&RunInterfaceIdle<0>));
		g_previousInterfaceIdle[1] = mem::RedirectCall(kInterfaceIdleCallAddresses[1], reinterpret_cast<void*>(&RunInterfaceIdle<1>));

		if (!g_previousInterfaceIdle[0] || !g_previousInterfaceIdle[1]) {
			MLOG("Recipe Menu Icons: Failed, could not find call.");

			return false;
		}

		MLOG("Recipe Menu Icons: Hooks installed.");

		return true;
	}

}
