#pragma once
// The module hands a hand-filled WorldPacket to session handlers that take typed client packets. Each handler
// name below is rewritten at the module's call sites so a plain packet is read into the packet type the
// handler asks for; an argument that is already a typed packet passes through unchanged.

#include <type_traits>

struct McmTbWire
{
    WorldPacket* raw;

    template<class P, class = std::enable_if_t<std::is_base_of_v<ClientPacket, P>>>
    operator P() const
    {
        WorldPacket copy(*raw);
        P typed;
        typed.ReadFromWorldPacket(copy);
        return typed;
    }
};

inline McmTbWire McmTbWireArg(WorldPacket& packet) { return McmTbWire{ &packet }; }
inline NullClientPacket McmTbWireArg() { return NullClientPacket(); }
template<class T>
inline T&& McmTbWireArg(T&& value) { return std::forward<T>(value); }

inline void WorldSession::QueuePacket(WorldPacket* packet)
{
    QueueBinaryPacket(std::unique_ptr<WorldPacket>(packet));
}

#define HandleAcceptTradeOpcode(...) HandleAcceptTradeOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleAreaTriggerOpcode(...) HandleAreaTriggerOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleAuctionPlaceBid(...) HandleAuctionPlaceBid(McmTbWireArg(__VA_ARGS__))
#define HandleAuctionRemoveItem(...) HandleAuctionRemoveItem(McmTbWireArg(__VA_ARGS__))
#define HandleAuctionSellItem(...) HandleAuctionSellItem(McmTbWireArg(__VA_ARGS__))
#define HandleAutoEquipItemOpcode(...) HandleAutoEquipItemOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleAutoStoreBagItemOpcode(...) HandleAutoStoreBagItemOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleAutostoreLootItemOpcode(...) HandleAutostoreLootItemOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleBattleFieldPortOpcode(...) HandleBattleFieldPortOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleBattlemasterJoinOpcode(...) HandleBattlemasterJoinOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleBattlefieldStatusOpcode(...) HandleBattlefieldStatusOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleBeginTradeOpcode(...) HandleBeginTradeOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleBuybackItem(...) HandleBuybackItem(McmTbWireArg(__VA_ARGS__))
#define HandleCancelTradeOpcode(...) HandleCancelTradeOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleCastSpellOpcode(...) HandleCastSpellOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleClearTradeItemOpcode(...) HandleClearTradeItemOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleDuelAcceptedOpcode(...) HandleDuelAcceptedOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleDuelCancelledOpcode(...) HandleDuelCancelledOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleForceSpeedChangeAckOpcodes(...) HandleForceSpeedChangeAckOpcodes(McmTbWireArg(__VA_ARGS__))
#define HandleGameObjectUseOpcode(...) HandleGameObjectUseOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGossipHelloOpcode(...) HandleGossipHelloOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGossipSelectOptionOpcode(...) HandleGossipSelectOptionOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGroupAcceptOpcode(...) HandleGroupAcceptOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGroupDisbandOpcode(...) HandleGroupDisbandOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGroupInviteOpcode(...) HandleGroupInviteOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGroupSetLeaderOpcode(...) HandleGroupSetLeaderOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGroupUninviteOpcode(...) HandleGroupUninviteOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGuildAcceptOpcode(...) HandleGuildAcceptOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGuildDeclineOpcode(...) HandleGuildDeclineOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGuildDemoteOpcode(...) HandleGuildDemoteOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGuildInviteOpcode(...) HandleGuildInviteOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGuildLeaderOpcode(...) HandleGuildLeaderOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGuildLeaveOpcode(...) HandleGuildLeaveOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGuildPromoteOpcode(...) HandleGuildPromoteOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleGuildRemoveOpcode(...) HandleGuildRemoveOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleInitiateTradeOpcode(...) HandleInitiateTradeOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleLeaveBattlefieldOpcode(...) HandleLeaveBattlefieldOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleLogoutCancelOpcode(...) HandleLogoutCancelOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleLootMethodOpcode(...) HandleLootMethodOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleLootMoneyOpcode(...) HandleLootMoneyOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleLootOpcode(...) HandleLootOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleLootReleaseOpcode(...) HandleLootReleaseOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleMailDelete(...) HandleMailDelete(McmTbWireArg(__VA_ARGS__))
#define HandleMailTakeItem(...) HandleMailTakeItem(McmTbWireArg(__VA_ARGS__))
#define HandleMailTakeMoney(...) HandleMailTakeMoney(McmTbWireArg(__VA_ARGS__))
#define HandleMountSpecialAnimOpcode(...) HandleMountSpecialAnimOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleMoveKnockBackAck(...) HandleMoveKnockBackAck(McmTbWireArg(__VA_ARGS__))
#define HandleMoveTeleportAckOpcode(...) HandleMoveTeleportAckOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleMoveWorldportAckOpcode(...) HandleMoveWorldportAckOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleMovementOpcodes(...) HandleMovementOpcodes(McmTbWireArg(__VA_ARGS__))
#define HandleOfferPetitionOpcode(...) HandleOfferPetitionOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleOpenItemOpcode(...) HandleOpenItemOpcode(McmTbWireArg(__VA_ARGS__))
#define HandlePetAbandon(...) HandlePetAbandon(McmTbWireArg(__VA_ARGS__))
#define HandlePetAction(...) HandlePetAction(McmTbWireArg(__VA_ARGS__))
#define HandlePetitionBuyOpcode(...) HandlePetitionBuyOpcode(McmTbWireArg(__VA_ARGS__))
#define HandlePetitionDeclineOpcode(...) HandlePetitionDeclineOpcode(McmTbWireArg(__VA_ARGS__))
#define HandlePetitionSignOpcode(...) HandlePetitionSignOpcode(McmTbWireArg(__VA_ARGS__))
#define HandlePushQuestToParty(...) HandlePushQuestToParty(McmTbWireArg(__VA_ARGS__))
#define HandleQueryNextMailTime(...) HandleQueryNextMailTime(McmTbWireArg(__VA_ARGS__))
#define HandleQuestConfirmAccept(...) HandleQuestConfirmAccept(McmTbWireArg(__VA_ARGS__))
#define HandleQuestgiverAcceptQuestOpcode(...) HandleQuestgiverAcceptQuestOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleRaidReadyCheckOpcode(...) HandleRaidReadyCheckOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleRandomRollOpcode(...) HandleRandomRollOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleReclaimCorpseOpcode(...) HandleReclaimCorpseOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleRepopRequestOpcode(...) HandleRepopRequestOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleResetInstancesOpcode(...) HandleResetInstancesOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleResurrectResponseOpcode(...) HandleResurrectResponseOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleSelfResOpcode(...) HandleSelfResOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleSellItemOpcode(...) HandleSellItemOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleSetTradeGoldOpcode(...) HandleSetTradeGoldOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleSetTradeItemOpcode(...) HandleSetTradeItemOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleSplitItemOpcode(...) HandleSplitItemOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleSummonResponseOpcode(...) HandleSummonResponseOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleTextEmoteOpcode(...) HandleTextEmoteOpcode(McmTbWireArg(__VA_ARGS__))
#define HandleTurnInPetitionOpcode(...) HandleTurnInPetitionOpcode(McmTbWireArg(__VA_ARGS__))
