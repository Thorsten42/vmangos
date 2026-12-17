

## Refund rules (as in Tortoise)

The refund NPC (npc_shop_refund) never lists shop categories 2 (skins), 7 and 8 (illusions/fashion) or item 51715, as Tortoise's own CanRefundShopItem does ("no skins illu's or fashion in auto refund"). Every skin token (spell 56053) sits in category 2 in `shop_items`, so the skin branch of the refund check is unreachable in Tortoise too; skins are not refundable on purpose. Lab card devops-398 (2026-12-17) checked this.
