/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef GOLDBOX_CLASSIC_VIEWS_DIALOGS_STORE_DIALOG_H
#define GOLDBOX_CLASSIC_VIEWS_DIALOGS_STORE_DIALOG_H

#include "goldbox/core/menu_item.h"
#include "goldbox/classic/views/dialogs/shop_base_dialog.h"

namespace Goldbox {

namespace Data {
class ADnDCharacter;
namespace Items {
struct CharacterItem;
}
} // namespace Data

namespace Classic {
namespace Views {
namespace Dialogs {

class PromptMessage;
class VerticalMenu;

/**
 * Item shop dialog (DIALOG_Shop equivalent).
 * Primary action: Buy (B) opens the item purchase sub-menu.
 * Purchases copy stock to the selected character without depleting it.
 * Payment uses that character's coins, or the pool if it alone can pay.
 * Exit text references "the Shopkeeper".
 */
class StoreDialog : public ShopBaseDialog {
public:
    StoreDialog(const Common::String &name = "Store");
    ~StoreDialog() override;

    void deactivate() override;
    bool msgKeypress(const KeypressMessage &msg) override;
    void handleMenuResult(const MenuResultMessage &result) override;
    void draw() override;

protected:
    void actionPrimary() override;
    void onShopActivate() override;

    /** What the shop asks for an item. */
    virtual uint32 itemPrice(const Goldbox::Data::Items::CharacterItem &item) const;
    /** The character paid for the item and has it. */
    virtual void onPurchased(const Goldbox::Data::ADnDCharacter &character,
        const Goldbox::Data::Items::CharacterItem &item) {
        (void)character; (void)item;
    }
    void showMessage(const Common::String &msg);

private:
    enum BuyStage {
        BUY_NONE = 0,
        BUY_SELECTOR
    };
    BuyStage _buyStage;

    MenuItemList _shopMenuItems;
    Common::Array<Common::String> _buyPromptOpts;
    VerticalMenu *_shopSelector;
    PromptMessage *_activePrompt;

    void buildShopItemList();
    void openBuySelector();
    void closeBuySelector();
    void handleShopSelectorResult(const MenuResultMessage &result);
    void attemptBuy();
};

} // namespace Dialogs
} // namespace Views
} // namespace Classic
} // namespace Goldbox

#endif // GOLDBOX_CLASSIC_VIEWS_DIALOGS_STORE_DIALOG_H
