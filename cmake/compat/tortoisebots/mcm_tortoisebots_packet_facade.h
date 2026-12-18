#pragma once
// Typed client packets built from a plain WorldPacket: the module hands a hand-filled WorldPacket to a session handler.

template<class P>
inline void McmTbPacketFacade(WorldSession* session, void (WorldSession::*handler)(P const&), WorldPacket const& source)
{
    WorldPacket raw(source);
    P typed;
    typed.ReadFromWorldPacket(raw);
    (session->*handler)(typed);
}

inline void WorldSession::HandleAcceptTradeOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Trade::AcceptTrade>(this, &WorldSession::HandleAcceptTradeOpcode, packet); }
inline void WorldSession::HandleAreaTriggerOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Misc::AreaTrigger>(this, &WorldSession::HandleAreaTriggerOpcode, packet); }
inline void WorldSession::HandleAuctionPlaceBid(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::AuctionHouse::AuctionPlaceBid>(this, &WorldSession::HandleAuctionPlaceBid, packet); }
inline void WorldSession::HandleAuctionRemoveItem(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::AuctionHouse::AuctionRemoveItem>(this, &WorldSession::HandleAuctionRemoveItem, packet); }
inline void WorldSession::HandleAuctionSellItem(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::AuctionHouse::AuctionSellItem>(this, &WorldSession::HandleAuctionSellItem, packet); }
inline void WorldSession::HandleAutoEquipItemOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Item::AutoEquipItem>(this, &WorldSession::HandleAutoEquipItemOpcode, packet); }
inline void WorldSession::HandleAutoStoreBagItemOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Item::AutoStoreBagItem>(this, &WorldSession::HandleAutoStoreBagItemOpcode, packet); }
inline void WorldSession::HandleAutostoreLootItemOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Loot::AutoStoreLootItem>(this, &WorldSession::HandleAutostoreLootItemOpcode, packet); }
inline void WorldSession::HandleBattleFieldPortOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Battleground::BattleFieldPort>(this, &WorldSession::HandleBattleFieldPortOpcode, packet); }
inline void WorldSession::HandleBattlefieldStatusOpcode(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleBattlefieldStatusOpcode, packet); }
inline void WorldSession::HandleBeginTradeOpcode(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleBeginTradeOpcode, packet); }
inline void WorldSession::HandleBuybackItem(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Item::BuybackItem>(this, &WorldSession::HandleBuybackItem, packet); }
inline void WorldSession::HandleCancelTradeOpcode(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleCancelTradeOpcode, packet); }
inline void WorldSession::HandleCastSpellOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Spell::CastSpell>(this, &WorldSession::HandleCastSpellOpcode, packet); }
inline void WorldSession::HandleClearTradeItemOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Trade::ClearTradeItem>(this, &WorldSession::HandleClearTradeItemOpcode, packet); }
inline void WorldSession::HandleDuelAcceptedOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Duel::DuelAccepted>(this, &WorldSession::HandleDuelAcceptedOpcode, packet); }
inline void WorldSession::HandleDuelCancelledOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Duel::DuelCancelled>(this, &WorldSession::HandleDuelCancelledOpcode, packet); }
inline void WorldSession::HandleForceSpeedChangeAckOpcodes(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Movement::MoveSpeedAck>(this, &WorldSession::HandleForceSpeedChangeAckOpcodes, packet); }
inline void WorldSession::HandleGameObjectUseOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Misc::GameObjectUse>(this, &WorldSession::HandleGameObjectUseOpcode, packet); }
inline void WorldSession::HandleGossipHelloOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Npc::GossipHello>(this, &WorldSession::HandleGossipHelloOpcode, packet); }
inline void WorldSession::HandleGossipSelectOptionOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Npc::GossipSelectOption>(this, &WorldSession::HandleGossipSelectOptionOpcode, packet); }
inline void WorldSession::HandleGroupAcceptOpcode(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleGroupAcceptOpcode, packet); }
inline void WorldSession::HandleGroupDisbandOpcode(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleGroupDisbandOpcode, packet); }
inline void WorldSession::HandleGroupInviteOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Group::GroupInvite>(this, &WorldSession::HandleGroupInviteOpcode, packet); }
inline void WorldSession::HandleGroupSetLeaderOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Group::GroupSetLeader>(this, &WorldSession::HandleGroupSetLeaderOpcode, packet); }
inline void WorldSession::HandleGroupUninviteOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Group::GroupUninvite>(this, &WorldSession::HandleGroupUninviteOpcode, packet); }
inline void WorldSession::HandleGuildAcceptOpcode(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleGuildAcceptOpcode, packet); }
inline void WorldSession::HandleGuildDeclineOpcode(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleGuildDeclineOpcode, packet); }
inline void WorldSession::HandleGuildDemoteOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Guild::GuildDemote>(this, &WorldSession::HandleGuildDemoteOpcode, packet); }
inline void WorldSession::HandleGuildInviteOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Guild::GuildInvite>(this, &WorldSession::HandleGuildInviteOpcode, packet); }
inline void WorldSession::HandleGuildLeaderOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Guild::GuildLeader>(this, &WorldSession::HandleGuildLeaderOpcode, packet); }
inline void WorldSession::HandleGuildLeaveOpcode(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleGuildLeaveOpcode, packet); }
inline void WorldSession::HandleGuildPromoteOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Guild::GuildPromote>(this, &WorldSession::HandleGuildPromoteOpcode, packet); }
inline void WorldSession::HandleGuildRemoveOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Guild::GuildRemove>(this, &WorldSession::HandleGuildRemoveOpcode, packet); }
inline void WorldSession::HandleInitiateTradeOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Trade::InitiateTrade>(this, &WorldSession::HandleInitiateTradeOpcode, packet); }
inline void WorldSession::HandleLeaveBattlefieldOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Battleground::LeaveBattlefield>(this, &WorldSession::HandleLeaveBattlefieldOpcode, packet); }
inline void WorldSession::HandleLogoutCancelOpcode(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleLogoutCancelOpcode, packet); }
inline void WorldSession::HandleLootMethodOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Group::LootMethod>(this, &WorldSession::HandleLootMethodOpcode, packet); }
inline void WorldSession::HandleLootMoneyOpcode(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleLootMoneyOpcode, packet); }
inline void WorldSession::HandleLootOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Loot::LootUnit>(this, &WorldSession::HandleLootOpcode, packet); }
inline void WorldSession::HandleLootReleaseOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Loot::LootRelease>(this, &WorldSession::HandleLootReleaseOpcode, packet); }
inline void WorldSession::HandleMailDelete(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Mail::MailDelete>(this, &WorldSession::HandleMailDelete, packet); }
inline void WorldSession::HandleMailTakeItem(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Mail::MailTakeItem>(this, &WorldSession::HandleMailTakeItem, packet); }
inline void WorldSession::HandleMailTakeMoney(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Mail::MailTakeMoney>(this, &WorldSession::HandleMailTakeMoney, packet); }
inline void WorldSession::HandleMountSpecialAnimOpcode(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleMountSpecialAnimOpcode, packet); }
inline void WorldSession::HandleMoveKnockBackAck(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Movement::MoveKnockBackAck>(this, &WorldSession::HandleMoveKnockBackAck, packet); }
inline void WorldSession::HandleMoveTeleportAckOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Movement::MoveTeleportAck>(this, &WorldSession::HandleMoveTeleportAckOpcode, packet); }
inline void WorldSession::HandleMovementOpcodes(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Movement::MovementPacket>(this, &WorldSession::HandleMovementOpcodes, packet); }
inline void WorldSession::HandleOfferPetitionOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Petition::OfferPetition>(this, &WorldSession::HandleOfferPetitionOpcode, packet); }
inline void WorldSession::HandleOpenItemOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Spell::OpenItem>(this, &WorldSession::HandleOpenItemOpcode, packet); }
inline void WorldSession::HandlePetAbandon(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Pet::PetAbandon>(this, &WorldSession::HandlePetAbandon, packet); }
inline void WorldSession::HandlePetAction(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Pet::PetAction>(this, &WorldSession::HandlePetAction, packet); }
inline void WorldSession::HandlePetitionBuyOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Petition::PetitionBuy>(this, &WorldSession::HandlePetitionBuyOpcode, packet); }
inline void WorldSession::HandlePetitionDeclineOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Petition::PetitionDecline>(this, &WorldSession::HandlePetitionDeclineOpcode, packet); }
inline void WorldSession::HandlePetitionSignOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Petition::PetitionSign>(this, &WorldSession::HandlePetitionSignOpcode, packet); }
inline void WorldSession::HandlePushQuestToParty(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Quest::PushQuestToParty>(this, &WorldSession::HandlePushQuestToParty, packet); }
inline void WorldSession::HandleQueryNextMailTime(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleQueryNextMailTime, packet); }
inline void WorldSession::HandleQuestConfirmAccept(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Quest::QuestConfirmAccept>(this, &WorldSession::HandleQuestConfirmAccept, packet); }
inline void WorldSession::HandleQuestgiverAcceptQuestOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Quest::QuestgiverAcceptQuest>(this, &WorldSession::HandleQuestgiverAcceptQuestOpcode, packet); }
inline void WorldSession::HandleRaidReadyCheckOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Group::RaidReadyCheckFromClient>(this, &WorldSession::HandleRaidReadyCheckOpcode, packet); }
inline void WorldSession::HandleRandomRollOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Group::RandomRoll>(this, &WorldSession::HandleRandomRollOpcode, packet); }
inline void WorldSession::HandleReclaimCorpseOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Misc::ReclaimCorpse>(this, &WorldSession::HandleReclaimCorpseOpcode, packet); }
inline void WorldSession::HandleRepopRequestOpcode(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleRepopRequestOpcode, packet); }
inline void WorldSession::HandleResetInstancesOpcode(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleResetInstancesOpcode, packet); }
inline void WorldSession::HandleResurrectResponseOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Misc::ResurrectResponse>(this, &WorldSession::HandleResurrectResponseOpcode, packet); }
inline void WorldSession::HandleSelfResOpcode(WorldPacket const& packet) { McmTbPacketFacade<NullClientPacket>(this, &WorldSession::HandleSelfResOpcode, packet); }
inline void WorldSession::HandleSellItemOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Item::SellItem>(this, &WorldSession::HandleSellItemOpcode, packet); }
inline void WorldSession::HandleSetTradeGoldOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Trade::SetTradeGold>(this, &WorldSession::HandleSetTradeGoldOpcode, packet); }
inline void WorldSession::HandleSetTradeItemOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Trade::SetTradeItem>(this, &WorldSession::HandleSetTradeItemOpcode, packet); }
inline void WorldSession::HandleSplitItemOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Item::SplitItem>(this, &WorldSession::HandleSplitItemOpcode, packet); }
inline void WorldSession::HandleSummonResponseOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Misc::SummonResponse>(this, &WorldSession::HandleSummonResponseOpcode, packet); }
inline void WorldSession::HandleTextEmoteOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Misc::TextEmote>(this, &WorldSession::HandleTextEmoteOpcode, packet); }
inline void WorldSession::HandleTurnInPetitionOpcode(WorldPacket const& packet) { McmTbPacketFacade<WorldPackets::Petition::TurnInPetition>(this, &WorldSession::HandleTurnInPetitionOpcode, packet); }

inline void WorldSession::QueuePacket(WorldPacket* packet) { QueueBinaryPacket(std::unique_ptr<WorldPacket>(packet)); }
inline void WorldSession::HandleMoveWorldportAckOpcode() { HandleMoveWorldportAckOpcode(NullClientPacket()); }
