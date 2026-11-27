USE [KN_online]
GO
SET NOCOUNT ON
GO

-- ==== 5_CreateTable_ACCOUNT_CHAR.sql ====
USE [KN_online]
GO

CREATE TABLE [ACCOUNT_CHAR] (
	[strAccountID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[bNation] tinyint NOT NULL,
	[bCharNum] tinyint NOT NULL,
	[strCharID1] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strCharID2] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strCharID3] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS
	CONSTRAINT [PK_ACCOUNT_CHAR] PRIMARY KEY CLUSTERED ([strAccountID])
)
GO
ALTER TABLE [ACCOUNT_CHAR] ADD CONSTRAINT [DF_ACCOUNT_CHAR_bCharNum] DEFAULT 0 FOR [bCharNum]
GO
GO

-- ==== 5_CreateTable_BATTLE.sql ====
USE [KN_online]
GO

CREATE TABLE [BATTLE] (
	[sIndex] smallint NOT NULL,
	[byNation] tinyint NOT NULL,
	[strUserName] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[byElmoArea] tinyint NOT NULL,
	[byKarusArea] tinyint NOT NULL,
	[byElmoAdvantage] tinyint NOT NULL,
	[byKarusAdvantage] tinyint NOT NULL,
	[byArea_1] tinyint NOT NULL,
	[byArea_2] tinyint NOT NULL,
	[byArea_3] tinyint NOT NULL,
	[byArea_4] tinyint NOT NULL,
	[byArea_5] tinyint NOT NULL,
	[byArea_6] tinyint NOT NULL,
	[byArea_7] tinyint NOT NULL,
	[byArea_8] tinyint NOT NULL,
	[byArea_9] tinyint NOT NULL,
	[byArea_10] tinyint NOT NULL,
	[byArea_11] tinyint NOT NULL
	CONSTRAINT [PK_BATTLE] PRIMARY KEY CLUSTERED ([sIndex])
)
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byElmoArea] DEFAULT 0 FOR [byElmoArea]
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byKarusArea] DEFAULT 0 FOR [byKarusArea]
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byElmoAdvantage] DEFAULT 0 FOR [byElmoAdvantage]
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byKarusAdvantage] DEFAULT 0 FOR [byKarusAdvantage]
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byArea_1] DEFAULT 0 FOR [byArea_1]
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byArea_2] DEFAULT 0 FOR [byArea_2]
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byArea_3] DEFAULT 0 FOR [byArea_3]
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byArea_4] DEFAULT 0 FOR [byArea_4]
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byArea_5] DEFAULT 0 FOR [byArea_5]
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byArea_6] DEFAULT 0 FOR [byArea_6]
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byArea_7] DEFAULT 0 FOR [byArea_7]
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byArea_8] DEFAULT 0 FOR [byArea_8]
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byArea_9] DEFAULT 0 FOR [byArea_9]
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byArea_10] DEFAULT 0 FOR [byArea_10]
GO
ALTER TABLE [BATTLE] ADD CONSTRAINT [DF_BATTLE_byArea_11] DEFAULT 0 FOR [byArea_11]
GO
GO

-- ==== 5_CreateTable_COEFFICIENT.sql ====
USE [KN_online]
GO

CREATE TABLE [COEFFICIENT] (
	[sClass] smallint NOT NULL,
	[ShortSword] float NOT NULL,
	[Sword] float NOT NULL,
	[Axe] float NOT NULL,
	[Club] float NOT NULL,
	[Spear] float NOT NULL,
	[Pole] float NOT NULL,
	[Staff] float NOT NULL,
	[Bow] float NOT NULL,
	[Hp] float NOT NULL,
	[Mp] float NOT NULL,
	[Sp] float NOT NULL,
	[Ac] float NOT NULL,
	[Hitrate] float NOT NULL,
	[Evasionrate] float NOT NULL
	CONSTRAINT [PK_COEFFICIENT] PRIMARY KEY CLUSTERED ([sClass])
)
GO
GO

-- ==== 5_CreateTable_CONCURRENT.sql ====
USE [KN_online]
GO

CREATE TABLE [CONCURRENT] (
	[serverid] tinyint NOT NULL,
	[zone1_count] smallint NOT NULL,
	[zone2_count] smallint NOT NULL,
	[zone3_count] smallint NOT NULL,
	[bz] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS
	CONSTRAINT [PK_CONCURRENT] PRIMARY KEY CLUSTERED ([serverid])
)
GO
GO

-- ==== 5_CreateTable_COPY_SERIAL_ITEM.sql ====
USE [KN_online]
GO

CREATE TABLE [COPY_SERIAL_ITEM] (
	[strUserId] char(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[byType] tinyint,
	[nPos] smallint,
	[ItemNum] binary(4),
	[ItemSerial] binary(8)
)
GO
GO

-- ==== 5_CreateTable_COPY_TEST.sql ====
USE [KN_online]
GO

CREATE TABLE [COPY_TEST] (
	[ITEMSERIAL] bigint NOT NULL
)
GO
GO

-- ==== 5_CreateTable_COUPON_SERIAL_LIST.sql ====
USE [KN_online]
GO

CREATE TABLE [COUPON_SERIAL_LIST] (
	[nIndex] int NOT NULL,
	[strSerialNum] varchar(16) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[nItemNum] int NOT NULL,
	[sItemCount] smallint NOT NULL
	CONSTRAINT [PK_COUPON_SERIAL_LIST] PRIMARY KEY CLUSTERED ([nIndex])
)
GO
GO

-- ==== 5_CreateTable_CURRENTUSER.sql ====
USE [KN_online]
GO

CREATE TABLE [CURRENTUSER] (
	[nServerNo] int NOT NULL,
	[strServerIP] varchar(20) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strAccountID] varchar(20) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strCharID] varchar(20) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strClientIP] varchar(20) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL
	CONSTRAINT [PK_CURRENTUSER] PRIMARY KEY CLUSTERED ([strAccountID])
)
GO
GO

-- ==== 5_CreateTable_EVENT.sql ====
USE [KN_online]
GO

CREATE TABLE [EVENT] (
	[ZoneNum] tinyint NOT NULL,
	[EventNum] smallint NOT NULL,
	[Type] tinyint NOT NULL,
	[Cond1] varchar(128) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Cond2] varchar(128) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Cond3] varchar(128) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Cond4] varchar(128) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Cond5] varchar(128) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Exec1] varchar(128) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[Exec2] varchar(128) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[Exec3] varchar(128) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[Exec4] varchar(128) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[Exec5] varchar(128) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL
)
GO
GO

-- ==== 5_CreateTable_EVENT_TRIGGER.sql ====
USE [KN_online]
GO

CREATE TABLE [EVENT_TRIGGER] (
	[nIndex] int NOT NULL,
	[bNpcType] tinyint NOT NULL,
	[sNpcID] smallint NOT NULL,
	[nTriggerNum] int NOT NULL
	CONSTRAINT [PK_EVENT_TRIGGER] PRIMARY KEY CLUSTERED ([nIndex])
)
GO
GO

-- ==== 5_CreateTable_FRIEND_LIST.sql ====
USE [KN_online]
GO

CREATE TABLE [FRIEND_LIST] (
	[strUserID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strFriend1] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend2] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend3] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend4] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend5] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend6] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend7] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend8] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend9] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend10] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend11] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend12] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend13] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend14] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend15] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend16] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend17] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend18] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend19] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend20] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend21] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend22] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend23] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strFriend24] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS
	CONSTRAINT [PK_FRIEND_LIST] PRIMARY KEY CLUSTERED ([strUserID])
)
GO
GO

-- ==== 5_CreateTable_HACKTOOL_USERLOG.sql ====
USE [KN_online]
GO

CREATE TABLE [HACKTOOL_USERLOG] (
	[strAccountID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strCharID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strHackToolName] varchar(512) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[tWriteTime] smalldatetime NOT NULL
)
GO
ALTER TABLE [HACKTOOL_USERLOG] ADD CONSTRAINT [DF_HACKTOOL_USERLOG_tWriteTime] DEFAULT getdate() FOR [tWriteTime]
GO
GO

-- ==== 5_CreateTable_HERO_USER.sql ====
USE [KN_online]
GO

CREATE TABLE [HERO_USER] (
	[shIndex] smallint NOT NULL,
	[strUserID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strNation] varchar(20) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strClass] varchar(30) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strAchievement] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS
)
GO
GO

-- ==== 5_CreateTable_HOME.sql ====
USE [KN_online]
GO

CREATE TABLE [HOME] (
	[Nation] tinyint NOT NULL,
	[ElmoZoneX] int NOT NULL,
	[ElmoZoneZ] int NOT NULL,
	[ElmoZoneLX] tinyint NOT NULL,
	[ElmoZoneLZ] tinyint NOT NULL,
	[KarusZoneX] int NOT NULL,
	[KarusZoneZ] int NOT NULL,
	[KarusZoneLX] tinyint NOT NULL,
	[KarusZoneLZ] tinyint NOT NULL,
	[FreeZoneX] int NOT NULL,
	[FreeZoneZ] int NOT NULL,
	[FreeZoneLX] tinyint NOT NULL,
	[FreeZoneLZ] tinyint NOT NULL,
	[BattleZoneX] int NOT NULL,
	[BattleZoneZ] int NOT NULL,
	[BattleZoneLX] tinyint NOT NULL,
	[BattleZoneLZ] tinyint NOT NULL,
	[BattleZone2X] int NOT NULL,
	[BattleZone2Z] int NOT NULL,
	[BattleZone2LX] tinyint NOT NULL,
	[BattleZone2LZ] tinyint NOT NULL
	CONSTRAINT [PK_HOME] PRIMARY KEY CLUSTERED ([Nation])
)
GO
GO

-- ==== 5_CreateTable_ITEM.sql ====
USE [KN_online]
GO

CREATE TABLE [ITEM] (
	[Num] int NOT NULL,
	[strName] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[Kind] tinyint NOT NULL,
	[Slot] tinyint NOT NULL,
	[Race] tinyint NOT NULL,
	[Class] tinyint NOT NULL,
	[Damage] smallint NOT NULL,
	[Delay] smallint NOT NULL,
	[Range] smallint NOT NULL,
	[Weight] smallint NOT NULL,
	[Duration] smallint NOT NULL,
	[BuyPrice] int NOT NULL,
	[SellPrice] int NOT NULL,
	[Ac] smallint NOT NULL,
	[Countable] tinyint NOT NULL,
	[Effect1] int NOT NULL,
	[Effect2] int NOT NULL,
	[ReqLevel] tinyint NOT NULL,
	[ReqLevelMax] tinyint NOT NULL,
	[ReqRank] tinyint NOT NULL,
	[ReqTitle] tinyint NOT NULL,
	[ReqStr] tinyint NOT NULL,
	[ReqSta] tinyint NOT NULL,
	[ReqDex] tinyint NOT NULL,
	[ReqIntel] tinyint NOT NULL,
	[ReqCha] tinyint NOT NULL,
	[SellingGroup] tinyint NOT NULL,
	[ItemType] tinyint NOT NULL,
	[Hitrate] smallint NOT NULL,
	[Evasionrate] smallint NOT NULL,
	[DaggerAc] smallint NOT NULL,
	[SwordAc] smallint NOT NULL,
	[MaceAc] smallint NOT NULL,
	[AxeAc] smallint NOT NULL,
	[SpearAc] smallint NOT NULL,
	[BowAc] smallint NOT NULL,
	[FireDamage] tinyint NOT NULL,
	[IceDamage] tinyint NOT NULL,
	[LightningDamage] tinyint NOT NULL,
	[PoisonDamage] tinyint NOT NULL,
	[HPDrain] tinyint NOT NULL,
	[MPDamage] tinyint NOT NULL,
	[MPDrain] tinyint NOT NULL,
	[MirrorDamage] tinyint NOT NULL,
	[Droprate] tinyint NOT NULL,
	[StrB] smallint NOT NULL,
	[StaB] smallint NOT NULL,
	[DexB] smallint NOT NULL,
	[IntelB] smallint NOT NULL,
	[ChaB] smallint NOT NULL,
	[MaxHpB] smallint NOT NULL,
	[MaxMpB] smallint NOT NULL,
	[FireR] smallint NOT NULL,
	[ColdR] smallint NOT NULL,
	[LightningR] smallint NOT NULL,
	[MagicR] smallint NOT NULL,
	[PoisonR] smallint NOT NULL,
	[CurseR] smallint NOT NULL
	CONSTRAINT [PK_ITEM] PRIMARY KEY CLUSTERED ([Num])
)
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_Kind] DEFAULT 0 FOR [Kind]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_Slot] DEFAULT 0 FOR [Slot]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_Race] DEFAULT 0 FOR [Race]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_Class] DEFAULT 1 FOR [Class]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_Damage] DEFAULT 0 FOR [Damage]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_Delay] DEFAULT 0 FOR [Delay]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_Range] DEFAULT 0 FOR [Range]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_Weight] DEFAULT 0 FOR [Weight]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_BuyPrice] DEFAULT 0 FOR [BuyPrice]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_Ac] DEFAULT 0 FOR [Ac]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_DaggerAc] DEFAULT 0 FOR [DaggerAc]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_SwordAc] DEFAULT 0 FOR [SwordAc]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_MaceAc] DEFAULT 0 FOR [MaceAc]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_AxeAc] DEFAULT 0 FOR [AxeAc]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_SpearAc] DEFAULT 0 FOR [SpearAc]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_BowAc] DEFAULT 0 FOR [BowAc]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_MirrorDamage] DEFAULT 0 FOR [MirrorDamage]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_Droprate] DEFAULT 0 FOR [Droprate]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_StrB] DEFAULT 0 FOR [StrB]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_StaB] DEFAULT 0 FOR [StaB]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_DexB] DEFAULT 0 FOR [DexB]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_IntelB] DEFAULT 0 FOR [IntelB]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_ChaB] DEFAULT 0 FOR [ChaB]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_FireR] DEFAULT 0 FOR [FireR]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_ColdR] DEFAULT 0 FOR [ColdR]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_LightningR] DEFAULT 0 FOR [LightningR]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_MagicR] DEFAULT 0 FOR [MagicR]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_PoisonR] DEFAULT 0 FOR [PoisonR]
GO
ALTER TABLE [ITEM] ADD CONSTRAINT [DF_ITEM_CurseR] DEFAULT 0 FOR [CurseR]
GO
GO

-- ==== 5_CreateTable_ITEMUP_PROBABILITY.sql ====
USE [KN_online]
GO

CREATE TABLE [ITEMUP_PROBABILITY] (
	[bType] tinyint NOT NULL,
	[nMaxSuccess] smallint NOT NULL,
	[nMaxFail] smallint NOT NULL,
	[nCurSuccess] smallint NOT NULL,
	[nCurFail] smallint NOT NULL
	CONSTRAINT [PK_ITEMUP_PROBABILITY] PRIMARY KEY CLUSTERED ([bType])
)
GO
ALTER TABLE [ITEMUP_PROBABILITY] ADD CONSTRAINT [DF_ITEMUP_PROBABILITY_nMaxSuccess] DEFAULT 0 FOR [nMaxSuccess]
GO
ALTER TABLE [ITEMUP_PROBABILITY] ADD CONSTRAINT [DF_ITEMUP_PROBABILITY_nMaxFail] DEFAULT 0 FOR [nMaxFail]
GO
ALTER TABLE [ITEMUP_PROBABILITY] ADD CONSTRAINT [DF_ITEMUP_PROBABILITY_nCurSuccess] DEFAULT 0 FOR [nCurSuccess]
GO
ALTER TABLE [ITEMUP_PROBABILITY] ADD CONSTRAINT [DF_ITEMUP_PROBABILITY_nCurFail] DEFAULT 0 FOR [nCurFail]
GO
GO

-- ==== 5_CreateTable_ITEM_EXCHANGE.sql ====
USE [KN_online]
GO

CREATE TABLE [ITEM_EXCHANGE] (
	[nIndex] int NOT NULL,
	[nNpcNum] smallint NOT NULL,
	[strNpcName] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strNote] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[bRandomFlag] tinyint NOT NULL,
	[nOriginItemNum1] int NOT NULL,
	[nOriginItemCount1] smallint NOT NULL,
	[nOriginItemNum2] int NOT NULL,
	[nOriginItemCount2] smallint NOT NULL,
	[nOriginItemNum3] int NOT NULL,
	[nOriginItemCount3] smallint NOT NULL,
	[nOriginItemNum4] int NOT NULL,
	[nOriginItemCount4] smallint NOT NULL,
	[nOriginItemNum5] int NOT NULL,
	[nOriginItemCount5] smallint NOT NULL,
	[nExchangeItemNum1] int NOT NULL,
	[nExchangeItemCount1] smallint NOT NULL,
	[nExchangeItemNum2] int NOT NULL,
	[nExchangeItemCount2] smallint NOT NULL,
	[nExchangeItemNum3] int NOT NULL,
	[nExchangeItemCount3] smallint NOT NULL,
	[nExchangeItemNum4] int NOT NULL,
	[nExchangeItemCount4] smallint NOT NULL,
	[nExchangeItemNum5] int NOT NULL,
	[nExchangeItemCount5] smallint NOT NULL
	CONSTRAINT [PK_ITEM_EXCHANGE] PRIMARY KEY CLUSTERED ([nIndex])
)
GO
GO

-- ==== 5_CreateTable_ITEM_GROUP.sql ====
USE [KN_online]
GO

CREATE TABLE [ITEM_GROUP] (
	[group] smallint NOT NULL,
	[name] varchar(30) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[item1] int NOT NULL,
	[item2] int NOT NULL,
	[item3] int NOT NULL,
	[item4] int NOT NULL,
	[item5] int NOT NULL,
	[item6] int NOT NULL,
	[item7] int NOT NULL,
	[item8] int NOT NULL,
	[item9] int NOT NULL,
	[item10] int NOT NULL,
	[item11] int NOT NULL,
	[item12] int NOT NULL,
	[item13] int NOT NULL,
	[item14] int NOT NULL,
	[item15] int NOT NULL,
	[item16] int NOT NULL,
	[item17] int NOT NULL,
	[item18] int NOT NULL,
	[item19] int NOT NULL,
	[item20] int NOT NULL,
	[item21] int NOT NULL,
	[item22] int NOT NULL,
	[item23] int NOT NULL,
	[item24] int NOT NULL,
	[item25] int NOT NULL,
	[item26] int NOT NULL,
	[item27] int NOT NULL,
	[item28] int NOT NULL,
	[item29] int NOT NULL,
	[item30] int NOT NULL
)
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item1] DEFAULT 0 FOR [item1]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item2] DEFAULT 0 FOR [item2]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item3] DEFAULT 0 FOR [item3]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item4] DEFAULT 0 FOR [item4]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item5] DEFAULT 0 FOR [item5]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item6] DEFAULT 0 FOR [item6]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item7] DEFAULT 0 FOR [item7]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item8] DEFAULT 0 FOR [item8]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item9] DEFAULT 0 FOR [item9]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item10] DEFAULT 0 FOR [item10]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item11] DEFAULT 0 FOR [item11]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item12] DEFAULT 0 FOR [item12]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item13] DEFAULT 0 FOR [item13]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item14] DEFAULT 0 FOR [item14]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item15] DEFAULT 0 FOR [item15]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item16] DEFAULT 0 FOR [item16]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item17] DEFAULT 0 FOR [item17]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item18] DEFAULT 0 FOR [item18]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item19] DEFAULT 0 FOR [item19]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item20] DEFAULT 0 FOR [item20]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item21] DEFAULT 0 FOR [item21]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item22] DEFAULT 0 FOR [item22]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item23] DEFAULT 0 FOR [item23]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item24] DEFAULT 0 FOR [item24]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item25] DEFAULT 0 FOR [item25]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item26] DEFAULT 0 FOR [item26]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item27] DEFAULT 0 FOR [item27]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item28] DEFAULT 0 FOR [item28]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item29] DEFAULT 0 FOR [item29]
GO
ALTER TABLE [ITEM_GROUP] ADD CONSTRAINT [DF_ITEM_GROUP_item30] DEFAULT 0 FOR [item30]
GO
GO

-- ==== 5_CreateTable_ITEM_UPGRADE.sql ====
USE [KN_online]
GO

CREATE TABLE [ITEM_UPGRADE] (
	[nIndex] int NOT NULL,
	[nNPCNum] smallint NOT NULL,
	[strName] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strNote] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[nOriginType] smallint NOT NULL,
	[nOriginItem] smallint NOT NULL,
	[nReqItem1] int NOT NULL,
	[nReqItem2] int NOT NULL,
	[nReqItem3] int NOT NULL,
	[nReqItem4] int NOT NULL,
	[nReqItem5] int NOT NULL,
	[nReqItem6] int NOT NULL,
	[nReqItem7] int NOT NULL,
	[nReqItem8] int NOT NULL,
	[nReqNoah] int NOT NULL,
	[bRateType] tinyint NOT NULL,
	[nGenRate] smallint NOT NULL,
	[nGiveItem] smallint NOT NULL
	CONSTRAINT [PK_ITEM_UPGRADE] PRIMARY KEY CLUSTERED ([nIndex])
)
GO
GO

-- ==== 5_CreateTable_KING_BALLOT_BOX.sql ====
USE [KN_online]
GO

CREATE TABLE [KING_BALLOT_BOX] (
	[strAccountID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strCharID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[byNation] tinyint NOT NULL,
	[strCandidacyID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL
)
GO
GO

-- ==== 5_CreateTable_KING_CANDIDACY_NOTICE_BOARD.sql ====
USE [KN_online]
GO

CREATE TABLE [KING_CANDIDACY_NOTICE_BOARD] (
	[strUserID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[byNation] tinyint NOT NULL,
	[sNoticeLen] smallint NOT NULL,
	[strNotice] varbinary(1024) NOT NULL
	CONSTRAINT [PK_KING_CANDIDACY_NOTICE_BOARD] PRIMARY KEY CLUSTERED ([strUserID])
)
GO
GO

-- ==== 5_CreateTable_KING_ELECTION_LIST.sql ====
USE [KN_online]
GO

CREATE TABLE [KING_ELECTION_LIST] (
	[byType] tinyint NOT NULL,
	[byNation] tinyint NOT NULL,
	[nKnights] smallint NOT NULL,
	[strName] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[nMoney] int NOT NULL
)
GO
GO

-- ==== 5_CreateTable_KING_SYSTEM.sql ====
USE [KN_online]
GO

CREATE TABLE [KING_SYSTEM] (
	[byNation] tinyint NOT NULL,
	[byType] tinyint NOT NULL,
	[sYear] smallint NOT NULL,
	[byMonth] tinyint NOT NULL,
	[byDay] tinyint NOT NULL,
	[byHour] tinyint NOT NULL,
	[byMinute] tinyint NOT NULL,
	[byImType] tinyint NOT NULL,
	[sImYear] smallint NOT NULL,
	[byImMonth] tinyint NOT NULL,
	[byImDay] tinyint NOT NULL,
	[byImHour] tinyint NOT NULL,
	[byImMinute] tinyint NOT NULL,
	[byNoahEvent] tinyint NOT NULL,
	[byNoahEvent_Day] tinyint NOT NULL,
	[byNoahEvent_Hour] tinyint NOT NULL,
	[byNoahEvent_Minute] tinyint NOT NULL,
	[sNoahEvent_Duration] smallint NOT NULL,
	[byExpEvent] tinyint NOT NULL,
	[byExpEvent_Day] tinyint NOT NULL,
	[byExpEvent_Hour] tinyint NOT NULL,
	[byExpEvent_Minute] tinyint NOT NULL,
	[sExpEvent_Duration] smallint NOT NULL,
	[nTribute] int NOT NULL,
	[byTerritoryTariff] tinyint NOT NULL,
	[nTerritoryTax] int NOT NULL,
	[nNationalTreasury] int NOT NULL,
	[strKingName] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strImRequestID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS
)
GO
ALTER TABLE [KING_SYSTEM] ADD CONSTRAINT [DF_KING_SYSTEM_byNoahEvent] DEFAULT 0 FOR [byNoahEvent]
GO
ALTER TABLE [KING_SYSTEM] ADD CONSTRAINT [DF_KING_SYSTEM_byExpEvent] DEFAULT 0 FOR [byExpEvent]
GO
ALTER TABLE [KING_SYSTEM] ADD CONSTRAINT [DF_KING_SYSTEM_nTribute] DEFAULT 0 FOR [nTribute]
GO
ALTER TABLE [KING_SYSTEM] ADD CONSTRAINT [DF_KING_SYSTEM_byTerritoryTariff] DEFAULT 0 FOR [byTerritoryTariff]
GO
ALTER TABLE [KING_SYSTEM] ADD CONSTRAINT [DF_KING_SYSTEM_nTerritoryTax] DEFAULT 0 FOR [nTerritoryTax]
GO
ALTER TABLE [KING_SYSTEM] ADD CONSTRAINT [DF_KING_SYSTEM_nNationalTreasury] DEFAULT 0 FOR [nNationalTreasury]
GO
GO

-- ==== 5_CreateTable_KNIGHTS.sql ====
USE [KN_online]
GO

CREATE TABLE [KNIGHTS] (
	[IDNum] smallint NOT NULL,
	[Flag] tinyint NOT NULL,
	[Nation] tinyint NOT NULL,
	[Ranking] tinyint NOT NULL,
	[IDName] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[Members] smallint NOT NULL,
	[Chief] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[ViceChief_1] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[ViceChief_2] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[ViceChief_3] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strEnemyName] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[byOldWarResult] tinyint NOT NULL,
	[nWarEnemyID] int NOT NULL,
	[nVictory] int NOT NULL,
	[nLose] int NOT NULL,
	[Gold] bigint NOT NULL,
	[Domination] smallint NOT NULL,
	[Points] int NOT NULL,
	[CreateTime] smalldatetime NOT NULL,
	[sMarkVersion] smallint NOT NULL,
	[sMarkLen] smallint NOT NULL,
	[Mark] image,
	[Stash] varchar(1600) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[bySiegeFlag] tinyint NOT NULL,
	[sAllianceKnights] smallint NOT NULL,
	[sCape] smallint NOT NULL
	CONSTRAINT [PK_KNIGHTS] PRIMARY KEY CLUSTERED ([IDNum])
)
GO
CREATE UNIQUE NONCLUSTERED INDEX [IX_KNIGHTS] ON [KNIGHTS] ([IDName])
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_Flag] DEFAULT 1 FOR [Flag]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_Ranking] DEFAULT 0 FOR [Ranking]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_Members] DEFAULT 1 FOR [Members]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_byOldWarResult] DEFAULT 0 FOR [byOldWarResult]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_nWarEnemyID] DEFAULT 0 FOR [nWarEnemyID]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_nVictory] DEFAULT 0 FOR [nVictory]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_nLose] DEFAULT 0 FOR [nLose]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_Gold] DEFAULT 0 FOR [Gold]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_Domination] DEFAULT 0 FOR [Domination]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_Points] DEFAULT 0 FOR [Points]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_CreateTime] DEFAULT getdate() FOR [CreateTime]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_sMarkVersion] DEFAULT 0 FOR [sMarkVersion]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_sMarkLen] DEFAULT 0 FOR [sMarkLen]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_bySiegeFlag] DEFAULT 0 FOR [bySiegeFlag]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_sAllianceKnights] DEFAULT 0 FOR [sAllianceKnights]
GO
ALTER TABLE [KNIGHTS] ADD CONSTRAINT [DF_KNIGHTS_sCape] DEFAULT -1 FOR [sCape]
GO
GO

-- ==== 5_CreateTable_KNIGHTS_ALLIANCE.sql ====
USE [KN_online]
GO

CREATE TABLE [KNIGHTS_ALLIANCE] (
	[sMainAllianceKnights] smallint NOT NULL,
	[sSubAllianceKnights] smallint NOT NULL,
	[sMercenaryClan_1] smallint NOT NULL,
	[sMercenaryClan_2] smallint NOT NULL
	CONSTRAINT [PK_KNIGHTS_ALLIANCE] PRIMARY KEY CLUSTERED ([sMainAllianceKnights])
)
GO
GO

-- ==== 5_CreateTable_KNIGHTS_CAPE.sql ====
USE [KN_online]
GO

CREATE TABLE [KNIGHTS_CAPE] (
	[sCapeIndex] smallint NOT NULL,
	[strName] varchar(30) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[nBuyPrice] int NOT NULL,
	[nDuration] int NOT NULL,
	[byGrade] tinyint NOT NULL
	CONSTRAINT [PK_KNIGHTS_CAPE] PRIMARY KEY CLUSTERED ([sCapeIndex])
)
GO
GO

-- ==== 5_CreateTable_KNIGHTS_RATING.sql ====
USE [KN_online]
GO

CREATE TABLE [KNIGHTS_RATING] (
	[nRank] int NOT NULL,
	[shIndex] smallint NOT NULL,
	[strName] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[nPoints] int NOT NULL
	CONSTRAINT [PK_KNIGHTS_RATING] PRIMARY KEY CLUSTERED ([nRank])
)
GO
GO

-- ==== 5_CreateTable_KNIGHTS_SIEGE_WARFARE.sql ====
USE [KN_online]
GO

CREATE TABLE [KNIGHTS_SIEGE_WARFARE] (
	[sCastleIndex] smallint NOT NULL,
	[sMasterKnights] smallint NOT NULL,
	[bySiegeType] tinyint NOT NULL,
	[byWarDay] tinyint NOT NULL,
	[byWarTime] tinyint NOT NULL,
	[byWarMinute] tinyint NOT NULL,
	[sChallengeList_1] smallint NOT NULL,
	[sChallengeList_2] smallint NOT NULL,
	[sChallengeList_3] smallint NOT NULL,
	[sChallengeList_4] smallint NOT NULL,
	[sChallengeList_5] smallint NOT NULL,
	[sChallengeList_6] smallint NOT NULL,
	[sChallengeList_7] smallint NOT NULL,
	[sChallengeList_8] smallint NOT NULL,
	[sChallengeList_9] smallint NOT NULL,
	[sChallengeList_10] smallint NOT NULL,
	[byWarRequestDay] tinyint NOT NULL,
	[byWarRequestTime] tinyint NOT NULL,
	[byWarRequestMinute] tinyint NOT NULL,
	[byGuerrillaWarDay] tinyint NOT NULL,
	[byGuerrillaWarTime] tinyint NOT NULL,
	[byGuerrillaWarMinute] tinyint NOT NULL,
	[strChallengeList] char(50) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[sMoradonTariff] smallint NOT NULL,
	[sDellosTariff] smallint NOT NULL,
	[nDungeonCharge] int NOT NULL,
	[nMoradonTax] int NOT NULL,
	[nDellosTax] int NOT NULL,
	[sRequestList_1] smallint NOT NULL,
	[sRequestList_2] smallint NOT NULL,
	[sRequestList_3] smallint NOT NULL,
	[sRequestList_4] smallint NOT NULL,
	[sRequestList_5] smallint NOT NULL,
	[sRequestList_6] smallint NOT NULL,
	[sRequestList_7] smallint NOT NULL,
	[sRequestList_8] smallint NOT NULL,
	[sRequestList_9] smallint NOT NULL,
	[sRequestList_10] smallint NOT NULL
	CONSTRAINT [PK_KNIGHTS_SIEGE_WARFARE] PRIMARY KEY CLUSTERED ([sCastleIndex])
)
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sChallengeList_7] DEFAULT 0 FOR [sChallengeList_7]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sChallengeList_8] DEFAULT 0 FOR [sChallengeList_8]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sChallengeList_9] DEFAULT 0 FOR [sChallengeList_9]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sChallengeList_10] DEFAULT 0 FOR [sChallengeList_10]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_byWarRequestDay] DEFAULT 3 FOR [byWarRequestDay]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_byWarRequestTime] DEFAULT 9 FOR [byWarRequestTime]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_byWarRequestMinute] DEFAULT 0 FOR [byWarRequestMinute]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_byGuerrillaWarDay] DEFAULT 1 FOR [byGuerrillaWarDay]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_byGuerrillaWarTime] DEFAULT 20 FOR [byGuerrillaWarTime]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_byGuerrillaWarMinute] DEFAULT 0 FOR [byGuerrillaWarMinute]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sMoradonTariff] DEFAULT 0 FOR [sMoradonTariff]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sDellosTariff] DEFAULT 0 FOR [sDellosTariff]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_nDungeonCharge] DEFAULT 0 FOR [nDungeonCharge]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_nMoradonTax] DEFAULT 0 FOR [nMoradonTax]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_nDellosTax] DEFAULT 0 FOR [nDellosTax]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sRequestList_1] DEFAULT 0 FOR [sRequestList_1]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sRequestList_2] DEFAULT 0 FOR [sRequestList_2]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sRequestList_3] DEFAULT 0 FOR [sRequestList_3]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sRequestList_4] DEFAULT 0 FOR [sRequestList_4]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sRequestList_5] DEFAULT 0 FOR [sRequestList_5]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sRequestList_6] DEFAULT 0 FOR [sRequestList_6]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sRequestList_7] DEFAULT 0 FOR [sRequestList_7]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sRequestList_8] DEFAULT 0 FOR [sRequestList_8]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sRequestList_9] DEFAULT 0 FOR [sRequestList_9]
GO
ALTER TABLE [KNIGHTS_SIEGE_WARFARE] ADD CONSTRAINT [DF_KNIGHTS_SIEGE_WARFARE_sRequestList_10] DEFAULT 0 FOR [sRequestList_10]
GO
GO

-- ==== 5_CreateTable_KNIGHTS_USER.sql ====
USE [KN_online]
GO

CREATE TABLE [KNIGHTS_USER] (
	[sIDNum] smallint NOT NULL,
	[strUserID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL
	CONSTRAINT [PK_KNIGHTS_USER] PRIMARY KEY CLUSTERED ([sIDNum], [strUserID])
)
GO
GO

-- ==== 5_CreateTable_K_MONSTER.sql ====
USE [KN_online]
GO

CREATE TABLE [K_MONSTER] (
	[sSid] smallint NOT NULL,
	[strName] varchar(30) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[sPid] smallint NOT NULL,
	[sSize] smallint NOT NULL,
	[iWeapon1] int NOT NULL,
	[iWeapon2] int NOT NULL,
	[byGroup] tinyint NOT NULL,
	[byActType] tinyint NOT NULL,
	[byType] tinyint NOT NULL,
	[byFamily] tinyint NOT NULL,
	[byRank] tinyint NOT NULL,
	[byTitle] tinyint NOT NULL,
	[iSellingGroup] int NOT NULL,
	[sLevel] smallint NOT NULL,
	[iExp] int NOT NULL,
	[iLoyalty] int NOT NULL,
	[iHpPoint] int NOT NULL,
	[sMpPoint] smallint NOT NULL,
	[sAtk] smallint NOT NULL,
	[sAc] smallint NOT NULL,
	[sHitRate] smallint NOT NULL,
	[sEvadeRate] smallint NOT NULL,
	[sDamage] smallint NOT NULL,
	[sAttackDelay] smallint NOT NULL,
	[bySpeed1] tinyint NOT NULL,
	[bySpeed2] tinyint NOT NULL,
	[sStandtime] smallint NOT NULL,
	[iMagic1] int NOT NULL,
	[iMagic2] int NOT NULL,
	[iMagic3] int NOT NULL,
	[sFireR] smallint NOT NULL,
	[sColdR] smallint NOT NULL,
	[sLightningR] smallint NOT NULL,
	[sMagicR] smallint NOT NULL,
	[sDiseaseR] smallint NOT NULL,
	[sPoisonR] smallint NOT NULL,
	[sLightR] smallint NOT NULL,
	[sBulk] smallint NOT NULL,
	[byAttackRange] tinyint NOT NULL,
	[bySearchRange] tinyint NOT NULL,
	[byTracingRange] tinyint NOT NULL,
	[iMoney] int NOT NULL,
	[sItem] smallint NOT NULL,
	[byDirectAttack] tinyint NOT NULL,
	[byMagicAttack] tinyint NOT NULL,
	[byMoneyType] tinyint NOT NULL
	CONSTRAINT [PK_K_MONSTER] PRIMARY KEY CLUSTERED ([sSid])
)
GO
GO

-- ==== 5_CreateTable_K_MONSTER_ITEM.sql ====
USE [KN_online]
GO

CREATE TABLE [K_MONSTER_ITEM] (
	[sIndex] smallint NOT NULL,
	[iItem01] int NOT NULL,
	[sPersent01] smallint NOT NULL,
	[iItem02] int NOT NULL,
	[sPersent02] smallint NOT NULL,
	[iItem03] int NOT NULL,
	[sPersent03] smallint NOT NULL,
	[iItem04] int NOT NULL,
	[sPersent04] smallint NOT NULL,
	[iItem05] int NOT NULL,
	[sPersent05] smallint NOT NULL
	CONSTRAINT [PK_K_MONSTER_ITEM] PRIMARY KEY CLUSTERED ([sIndex])
)
GO
GO

-- ==== 5_CreateTable_K_NPC.sql ====
USE [KN_online]
GO

CREATE TABLE [K_NPC] (
	[sSid] smallint NOT NULL,
	[strName] varchar(30) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[sPid] smallint NOT NULL,
	[sSize] smallint NOT NULL,
	[iWeapon1] int NOT NULL,
	[iWeapon2] int NOT NULL,
	[byGroup] tinyint NOT NULL,
	[byActType] tinyint NOT NULL,
	[byType] tinyint NOT NULL,
	[byFamily] tinyint NOT NULL,
	[byRank] tinyint NOT NULL,
	[byTitle] tinyint NOT NULL,
	[iSellingGroup] int NOT NULL,
	[sLevel] smallint NOT NULL,
	[iExp] int NOT NULL,
	[iLoyalty] int NOT NULL,
	[iHpPoint] int NOT NULL,
	[sMpPoint] smallint NOT NULL,
	[sAtk] smallint NOT NULL,
	[sAc] smallint NOT NULL,
	[sHitRate] smallint NOT NULL,
	[sEvadeRate] smallint NOT NULL,
	[sDamage] smallint NOT NULL,
	[sAttackDelay] smallint NOT NULL,
	[bySpeed1] tinyint NOT NULL,
	[bySpeed2] tinyint NOT NULL,
	[sStandtime] smallint NOT NULL,
	[iMagic1] int NOT NULL,
	[iMagic2] int NOT NULL,
	[iMagic3] int NOT NULL,
	[sFireR] smallint NOT NULL,
	[sColdR] smallint NOT NULL,
	[sLightningR] smallint NOT NULL,
	[sMagicR] smallint NOT NULL,
	[sDiseaseR] smallint NOT NULL,
	[sPoisonR] smallint NOT NULL,
	[sLightR] smallint NOT NULL,
	[sBulk] smallint NOT NULL,
	[byAttackRange] tinyint NOT NULL,
	[bySearchRange] tinyint NOT NULL,
	[byTracingRange] tinyint NOT NULL,
	[iMoney] int NOT NULL,
	[sItem] smallint NOT NULL,
	[byDirectAttack] tinyint NOT NULL,
	[byMagicAttack] tinyint NOT NULL,
	[byMoneyType] tinyint NOT NULL
	CONSTRAINT [PK_K_NPC] PRIMARY KEY CLUSTERED ([sSid])
)
GO
GO

-- ==== 5_CreateTable_K_NPCPOS.sql ====
USE [KN_online]
GO

CREATE TABLE [K_NPCPOS] (
	[ZoneID] smallint NOT NULL,
	[NpcID] int NOT NULL,
	[ActType] tinyint NOT NULL,
	[RegenType] tinyint NOT NULL,
	[DungeonFamily] tinyint NOT NULL,
	[SpecialType] tinyint NOT NULL,
	[TrapNumber] tinyint NOT NULL,
	[LeftX] int NOT NULL,
	[TopZ] int NOT NULL,
	[RightX] int NOT NULL,
	[BottomZ] int NOT NULL,
	[LimitMinZ] int NOT NULL,
	[LimitMinX] int NOT NULL,
	[LimitMaxX] int NOT NULL,
	[LimitMaxZ] int NOT NULL,
	[NumNPC] tinyint NOT NULL,
	[RegTime] smallint NOT NULL,
	[byDirection] int NOT NULL,
	[DotCnt] tinyint NOT NULL,
	[path] text COLLATE SQL_Latin1_General_CP1_CI_AS
)
GO
GO

-- ==== 5_CreateTable_K_NPC_ITEM.sql ====
USE [KN_online]
GO

CREATE TABLE [K_NPC_ITEM] (
	[sIndex] smallint NOT NULL,
	[iItem01] int NOT NULL,
	[sPersent01] smallint,
	[iItem02] int,
	[sPersent02] smallint,
	[iItem03] int,
	[sPersent03] smallint,
	[iItem04] int,
	[sPersent04] smallint,
	[iItem05] int,
	[sPersent05] smallint
	CONSTRAINT [PK_K_NPC_ITEM] PRIMARY KEY CLUSTERED ([sIndex])
)
GO
GO

-- ==== 5_CreateTable_K_NPC_MOVE_ITEM.sql ====
USE [KN_online]
GO

CREATE TABLE [K_NPC_MOVE_ITEM] (
	[sCastleIndex] smallint NOT NULL,
	[byChangeItem] int,
	[sChangeSid] int,
	[byMoveItem] int,
	[sMoveMinX] smallint,
	[sMoveMinY] smallint,
	[sMoveMaxX] smallint,
	[sMoveMaxY] smallint
	CONSTRAINT [PK_K_NPC_MOVE_ITEM] PRIMARY KEY CLUSTERED ([sCastleIndex])
)
GO
GO

-- ==== 5_CreateTable_LEVEL_UP.sql ====
USE [KN_online]
GO

CREATE TABLE [LEVEL_UP] (
	[level] tinyint NOT NULL,
	[Exp] int NOT NULL
	CONSTRAINT [PK_LEVEL_UP] PRIMARY KEY CLUSTERED ([level])
)
GO
GO

-- ==== 5_CreateTable_MAGIC.sql ====
USE [KN_online]
GO

CREATE TABLE [MAGIC] (
	[MagicNum] int NOT NULL,
	[EnName] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[KrName] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Description] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[BeforeAction] tinyint NOT NULL,
	[TargetAction] tinyint NOT NULL,
	[SelfEffect] tinyint NOT NULL,
	[FlyingEffect] tinyint NOT NULL,
	[TargetEffect] smallint NOT NULL,
	[Moral] tinyint NOT NULL,
	[SkillLevel] smallint NOT NULL,
	[Skill] smallint NOT NULL,
	[Msp] smallint NOT NULL,
	[HP] smallint NOT NULL,
	[ItemGroup] tinyint NOT NULL,
	[UseItem] int NOT NULL,
	[CastTime] tinyint NOT NULL,
	[ReCastTime] tinyint NOT NULL,
	[SuccessRate] tinyint NOT NULL,
	[Type1] tinyint NOT NULL,
	[Type2] tinyint NOT NULL,
	[Range] smallint NOT NULL,
	[Etc] tinyint NOT NULL,
	[Event] int NOT NULL
	CONSTRAINT [PK_MAGIC] PRIMARY KEY CLUSTERED ([MagicNum])
)
GO
GO

-- ==== 5_CreateTable_MAGIC_TYPE1.sql ====
USE [KN_online]
GO

CREATE TABLE [MAGIC_TYPE1] (
	[iNum] int NOT NULL,
	[Name] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Description] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Type] tinyint NOT NULL,
	[HitRate] smallint NOT NULL,
	[Hit] smallint NOT NULL,
	[AddDamage] smallint NOT NULL,
	[Delay] tinyint NOT NULL,
	[ComboType] tinyint NOT NULL,
	[ComboCount] tinyint NOT NULL,
	[ComboDamage] smallint NOT NULL,
	[Range] smallint NOT NULL
	CONSTRAINT [PK_MAGIC_TYPE1] PRIMARY KEY CLUSTERED ([iNum])
)
GO
GO

-- ==== 5_CreateTable_MAGIC_TYPE2.sql ====
USE [KN_online]
GO

CREATE TABLE [MAGIC_TYPE2] (
	[iNum] int NOT NULL,
	[Name] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Description] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[HitType] tinyint NOT NULL,
	[HitRate] smallint NOT NULL,
	[AddDamage] smallint NOT NULL,
	[AddRange] smallint NOT NULL,
	[NeedArrow] tinyint NOT NULL,
	[AddDamagePlus] smallint NOT NULL
	CONSTRAINT [PK_MAGIC_TYPE2] PRIMARY KEY CLUSTERED ([iNum])
)
GO
GO

-- ==== 5_CreateTable_MAGIC_TYPE3.sql ====
USE [KN_online]
GO

CREATE TABLE [MAGIC_TYPE3] (
	[iNum] int NOT NULL,
	[Name] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Description] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Radius] tinyint NOT NULL,
	[Angle] smallint NOT NULL,
	[DirectType] tinyint NOT NULL,
	[FirstDamage] smallint NOT NULL,
	[EndDamage] smallint NOT NULL,
	[TimeDamage] smallint NOT NULL,
	[Duration] tinyint NOT NULL,
	[Attribute] tinyint NOT NULL
	CONSTRAINT [PK_MAGIC_TYPE3] PRIMARY KEY CLUSTERED ([iNum])
)
GO
GO

-- ==== 5_CreateTable_MAGIC_TYPE4.sql ====
USE [KN_online]
GO

CREATE TABLE [MAGIC_TYPE4] (
	[iNum] int NOT NULL,
	[Name] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Description] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[BuffType] tinyint NOT NULL,
	[Radius] tinyint NOT NULL,
	[Duration] smallint NOT NULL,
	[AttackSpeed] tinyint NOT NULL,
	[Speed] tinyint NOT NULL,
	[AC] smallint NOT NULL,
	[ACPct] smallint NOT NULL,
	[Attack] tinyint NOT NULL,
	[MagicAttack] tinyint NOT NULL,
	[MaxHP] smallint NOT NULL,
	[MaxHpPct] smallint NOT NULL,
	[MaxMP] smallint NOT NULL,
	[MaxMpPct] smallint NOT NULL,
	[HitRate] tinyint NOT NULL,
	[AvoidRate] smallint NOT NULL,
	[Str] smallint NOT NULL,
	[Sta] smallint NOT NULL,
	[Dex] smallint NOT NULL,
	[Intel] smallint NOT NULL,
	[Cha] smallint NOT NULL,
	[FireR] tinyint NOT NULL,
	[ColdR] tinyint NOT NULL,
	[LightningR] tinyint NOT NULL,
	[MagicR] tinyint NOT NULL,
	[DiseaseR] tinyint NOT NULL,
	[PoisonR] tinyint NOT NULL,
	[ExpPct] tinyint NOT NULL
	CONSTRAINT [PK_MAGIC_TYPE4] PRIMARY KEY CLUSTERED ([iNum])
)
GO
GO

-- ==== 5_CreateTable_MAGIC_TYPE5.sql ====
USE [KN_online]
GO

CREATE TABLE [MAGIC_TYPE5] (
	[iNum] int NOT NULL,
	[Name] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Description] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Type] tinyint NOT NULL,
	[ExpRecover] tinyint NOT NULL,
	[NeedStone] smallint NOT NULL
	CONSTRAINT [PK_MAGIC_TYPE5] PRIMARY KEY CLUSTERED ([iNum])
)
GO
GO

-- ==== 5_CreateTable_MAGIC_TYPE6.sql ====
USE [KN_online]
GO

CREATE TABLE [MAGIC_TYPE6] (
	[iNum] int NOT NULL,
	[Name] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[Description] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Size] smallint NOT NULL,
	[TransformID] smallint NOT NULL,
	[Duration] smallint NOT NULL,
	[MaxHp] smallint NOT NULL,
	[MaxMp] smallint NOT NULL,
	[Speed] tinyint NOT NULL,
	[AttackSpeed] smallint NOT NULL,
	[TotalHit] smallint NOT NULL,
	[TotalAc] smallint NOT NULL,
	[TotalHitRate] smallint NOT NULL,
	[TotalEvasionRate] smallint NOT NULL,
	[TotalFireR] smallint NOT NULL,
	[TotalColdR] smallint NOT NULL,
	[TotalLightningR] smallint NOT NULL,
	[TotalMagicR] smallint NOT NULL,
	[TotalDiseaseR] smallint NOT NULL,
	[TotalPoisonR] smallint NOT NULL,
	[Class] smallint NOT NULL,
	[UserSkillUse] tinyint NOT NULL,
	[NeedItem] tinyint NOT NULL,
	[SkillSuccessRate] tinyint NOT NULL,
	[MonsterFriendly] tinyint NOT NULL
	CONSTRAINT [PK_MAGIC_TYPE6] PRIMARY KEY CLUSTERED ([iNum])
)
GO
GO

-- ==== 5_CreateTable_MAGIC_TYPE7.sql ====
USE [KN_online]
GO

CREATE TABLE [MAGIC_TYPE7] (
	[nIndex] int NOT NULL,
	[strName] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strNote] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[byValidGroup] tinyint NOT NULL,
	[byNatoinChange] tinyint NOT NULL,
	[shMonsterNum] smallint NOT NULL,
	[byTargetChange] tinyint NOT NULL,
	[byStateChange] tinyint NOT NULL,
	[byRadius] tinyint NOT NULL,
	[shHitrate] smallint NOT NULL,
	[shDuration] smallint NOT NULL,
	[shDamage] smallint NOT NULL,
	[byVisoin] tinyint NOT NULL,
	[nNeedItem] int NOT NULL
	CONSTRAINT [PK_MAGIC_TYPE7] PRIMARY KEY CLUSTERED ([nIndex])
)
GO
GO

-- ==== 5_CreateTable_MAGIC_TYPE8.sql ====
USE [KN_online]
GO

CREATE TABLE [MAGIC_TYPE8] (
	[iNum] int NOT NULL,
	[Name] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Description] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Target] tinyint NOT NULL,
	[Radius] smallint NOT NULL,
	[WarpType] tinyint NOT NULL,
	[ExpRecover] smallint NOT NULL
	CONSTRAINT [PK_MAGIC_TYPE8] PRIMARY KEY CLUSTERED ([iNum])
)
GO
GO

-- ==== 5_CreateTable_MAGIC_TYPE9.sql ====
USE [KN_online]
GO

CREATE TABLE [MAGIC_TYPE9] (
	[iNum] int NOT NULL,
	[Name] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[Description] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[ValidGroup] tinyint NOT NULL,
	[NationChange] tinyint NOT NULL,
	[MonsterNum] smallint NOT NULL,
	[TargetChange] tinyint NOT NULL,
	[StateChange] tinyint NOT NULL,
	[Radius] smallint NOT NULL,
	[Hitrate] smallint NOT NULL,
	[Duration] smallint NOT NULL,
	[AddDamage] smallint NOT NULL,
	[Vision] smallint NOT NULL,
	[NeedItem] int NOT NULL
	CONSTRAINT [PK_MAGIC_TYPE9] PRIMARY KEY CLUSTERED ([iNum])
)
GO
GO

-- ==== 5_CreateTable_MAKE_DEFENSIVE.sql ====
USE [KN_online]
GO

CREATE TABLE [MAKE_DEFENSIVE] (
	[byLevel] tinyint NOT NULL,
	[sClass_1] smallint NOT NULL,
	[sClass_2] smallint NOT NULL,
	[sClass_3] smallint NOT NULL,
	[sClass_4] smallint NOT NULL,
	[sClass_5] smallint NOT NULL,
	[sClass_6] smallint NOT NULL,
	[sClass_7] smallint NOT NULL
	CONSTRAINT [PK_MAKE_DEFENSIVE] PRIMARY KEY CLUSTERED ([byLevel])
)
GO
GO

-- ==== 5_CreateTable_MAKE_ITEM.sql ====
USE [KN_online]
GO

CREATE TABLE [MAKE_ITEM] (
	[sIndex] smallint NOT NULL,
	[strItemInfo] varchar(20) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[iItemCode] int NOT NULL,
	[byItemLevel] tinyint NOT NULL
	CONSTRAINT [PK_MAKE_ITEM] PRIMARY KEY CLUSTERED ([sIndex])
)
GO
ALTER TABLE [MAKE_ITEM] ADD CONSTRAINT [DF_MAKE_ITEM_byItemLevel] DEFAULT 0 FOR [byItemLevel]
GO
GO

-- ==== 5_CreateTable_MAKE_ITEM_GRADECODE.sql ====
USE [KN_online]
GO

CREATE TABLE [MAKE_ITEM_GRADECODE] (
	[byItemIndex] tinyint NOT NULL,
	[byGrade_1] smallint NOT NULL,
	[byGrade_2] smallint NOT NULL,
	[byGrade_3] smallint NOT NULL,
	[byGrade_4] smallint NOT NULL,
	[byGrade_5] smallint NOT NULL,
	[byGrade_6] smallint NOT NULL,
	[byGrade_7] smallint NOT NULL,
	[byGrade_8] smallint NOT NULL,
	[byGrade_9] smallint NOT NULL
	CONSTRAINT [PK_MAKE_ITEM_GRADECODE] PRIMARY KEY CLUSTERED ([byItemIndex])
)
GO
GO

-- ==== 5_CreateTable_MAKE_ITEM_GROUP.sql ====
USE [KN_online]
GO

CREATE TABLE [MAKE_ITEM_GROUP] (
	[iItemGroupNum] int NOT NULL,
	[iItem_1] int NOT NULL,
	[iItem_2] int NOT NULL,
	[iItem_3] int NOT NULL,
	[iItem_4] int NOT NULL,
	[iItem_5] int NOT NULL,
	[iItem_6] int NOT NULL,
	[iItem_7] int NOT NULL,
	[iItem_8] int NOT NULL,
	[iItem_9] int NOT NULL,
	[iItem_10] int NOT NULL,
	[iItem_11] int NOT NULL,
	[iItem_12] int NOT NULL,
	[iItem_13] int NOT NULL,
	[iItem_14] int NOT NULL,
	[iItem_15] int NOT NULL,
	[iItem_16] int NOT NULL,
	[iItem_17] int NOT NULL,
	[iItem_18] int NOT NULL,
	[iItem_19] int NOT NULL,
	[iItem_20] int NOT NULL,
	[iItem_21] int NOT NULL,
	[iItem_22] int NOT NULL,
	[iItem_23] int NOT NULL,
	[iItem_24] int NOT NULL,
	[iItem_25] int NOT NULL,
	[iItem_26] int NOT NULL,
	[iItem_27] int NOT NULL,
	[iItem_28] int NOT NULL,
	[iItem_29] int NOT NULL,
	[iItem_30] int NOT NULL
	CONSTRAINT [PK_MAKE_ITEM_GROUP] PRIMARY KEY CLUSTERED ([iItemGroupNum])
)
GO
GO

-- ==== 5_CreateTable_MAKE_ITEM_LARECODE.sql ====
USE [KN_online]
GO

CREATE TABLE [MAKE_ITEM_LARECODE] (
	[byLevelGrade] tinyint NOT NULL,
	[sUpgradeItem] smallint NOT NULL,
	[sLareItem] smallint NOT NULL,
	[sMagicItem] smallint NOT NULL,
	[sGereralItem] smallint NOT NULL
	CONSTRAINT [PK_MAKE_ITEM_LARECODE] PRIMARY KEY CLUSTERED ([byLevelGrade])
)
GO
ALTER TABLE [MAKE_ITEM_LARECODE] ADD CONSTRAINT [DF_MAKE_ITEM_LARECODE_sUpgradeItem] DEFAULT 0 FOR [sUpgradeItem]
GO
ALTER TABLE [MAKE_ITEM_LARECODE] ADD CONSTRAINT [DF_MAKE_ITEM_LARECODE_sLareItem] DEFAULT 0 FOR [sLareItem]
GO
ALTER TABLE [MAKE_ITEM_LARECODE] ADD CONSTRAINT [DF_MAKE_ITEM_LARECODE_sMagicItem] DEFAULT 0 FOR [sMagicItem]
GO
ALTER TABLE [MAKE_ITEM_LARECODE] ADD CONSTRAINT [DF_MAKE_ITEM_LARECODE_sGereralItem] DEFAULT 0 FOR [sGereralItem]
GO
GO

-- ==== 5_CreateTable_MAKE_WEAPON.sql ====
USE [KN_online]
GO

CREATE TABLE [MAKE_WEAPON] (
	[byLevel] tinyint NOT NULL,
	[sClass_1] smallint NOT NULL,
	[sClass_2] smallint NOT NULL,
	[sClass_3] smallint NOT NULL,
	[sClass_4] smallint NOT NULL,
	[sClass_5] smallint NOT NULL,
	[sClass_6] smallint NOT NULL,
	[sClass_7] smallint NOT NULL,
	[sClass_8] smallint NOT NULL,
	[sClass_9] smallint NOT NULL,
	[sClass_10] smallint NOT NULL,
	[sClass_11] smallint NOT NULL,
	[sClass_12] smallint NOT NULL
	CONSTRAINT [PK_MAKE_WEAPON] PRIMARY KEY CLUSTERED ([byLevel])
)
GO
GO

-- ==== 5_CreateTable_MONSTER_CHALLENGE.sql ====
USE [KN_online]
GO

CREATE TABLE [MONSTER_CHALLENGE] (
	[sIndex] smallint NOT NULL,
	[bStartTime1] tinyint NOT NULL,
	[bStartTime2] tinyint NOT NULL,
	[bStartTime3] tinyint NOT NULL,
	[bLevelMin] tinyint NOT NULL,
	[bLevelMax] tinyint NOT NULL
	CONSTRAINT [PK_MONSTER_CHALLENGE] PRIMARY KEY CLUSTERED ([sIndex])
)
GO
GO

-- ==== 5_CreateTable_MONSTER_CHALLENGE_SUMMON_LIST.sql ====
USE [KN_online]
GO

CREATE TABLE [MONSTER_CHALLENGE_SUMMON_LIST] (
	[sIndex] smallint NOT NULL,
	[bLevel] tinyint NOT NULL,
	[bStage] tinyint NOT NULL,
	[bStageLevel] tinyint NOT NULL,
	[sTime] smallint NOT NULL,
	[sSid] smallint NOT NULL,
	[sCount] smallint NOT NULL,
	[sPosX] smallint NOT NULL,
	[sPosZ] smallint NOT NULL,
	[bRange] tinyint NOT NULL
	CONSTRAINT [PK_MONSTER_CHALLENGE_SUMMON_LIST] PRIMARY KEY CLUSTERED ([sIndex])
)
GO
ALTER TABLE [MONSTER_CHALLENGE_SUMMON_LIST] ADD CONSTRAINT [DF_MONSTER_CHALLENGE_SUMMON_LIST_bStageLevel] DEFAULT 0 FOR [bStageLevel]
GO
GO

-- ==== 5_CreateTable_MONSTER_ITEM_TEST.sql ====
USE [KN_online]
GO

CREATE TABLE [MONSTER_ITEM_TEST] (
	[sIndex] smallint NOT NULL,
	[iItem01] int,
	[sPersent01] smallint,
	[iItem02] int,
	[sPersent02] smallint,
	[iItem03] int,
	[sPersent03] smallint,
	[iItem04] int,
	[sPersent04] smallint,
	[iItem05] int,
	[sPersent05] smallint
)
GO
GO

-- ==== 5_CreateTable_MONSTER_SUMMON_LIST.sql ====
USE [KN_online]
GO

CREATE TABLE [MONSTER_SUMMON_LIST] (
	[sSid] smallint NOT NULL,
	[strName] varchar(31) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[sLevel] smallint NOT NULL,
	[sProbability] smallint NOT NULL,
	[bType] tinyint NOT NULL
	CONSTRAINT [PK_MONSTER_SUMMON_LIST] PRIMARY KEY CLUSTERED ([sSid])
)
GO
ALTER TABLE [MONSTER_SUMMON_LIST] ADD CONSTRAINT [DF_MONSTER_SUMMON_LIST_bType] DEFAULT 0 FOR [bType]
GO
GO

-- ==== 5_CreateTable_PROGRAMLIST_LOG.sql ====
USE [KN_online]
GO

CREATE TABLE [PROGRAMLIST_LOG] (
	[id] int NOT NULL,
	[strAccountID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strCharID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strHackToolName] varchar(1024) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[tWriteTime] smalldatetime NOT NULL
	CONSTRAINT [PK_PROGRAMLIST_LOG] PRIMARY KEY CLUSTERED ([id])
)
GO
ALTER TABLE [PROGRAMLIST_LOG] ADD CONSTRAINT [DF_PROGRAMLIST_LOG_tWriteTime] DEFAULT getdate() FOR [tWriteTime]
GO
GO

-- ==== 5_CreateTable_RENTAL_ITEM.sql ====
USE [KN_online]
GO

CREATE TABLE [RENTAL_ITEM] (
	[nRentalIndex] int NOT NULL,
	[nItemIndex] int NOT NULL,
	[sDurability] smallint NOT NULL,
	[nSerialNumber] bigint NOT NULL,
	[byRegType] tinyint NOT NULL,
	[byItemType] tinyint NOT NULL,
	[byClass] tinyint NOT NULL,
	[sRentalTime] smallint NOT NULL,
	[nRentalMoney] int NOT NULL,
	[strLenderCharID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strLenderAcID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strBorrowerCharID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strBorrowerAcID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[timeLender] smalldatetime,
	[timeRegister] smalldatetime NOT NULL
	CONSTRAINT [PK_RENTAL_ITEM] PRIMARY KEY CLUSTERED ([nRentalIndex])
)
GO
ALTER TABLE [RENTAL_ITEM] ADD CONSTRAINT [DF_RENTAL_ITEM_sDurability] DEFAULT 0 FOR [sDurability]
GO
ALTER TABLE [RENTAL_ITEM] ADD CONSTRAINT [DF_RENTAL_ITEM_byRegType] DEFAULT 0 FOR [byRegType]
GO
ALTER TABLE [RENTAL_ITEM] ADD CONSTRAINT [DF_RENTAL_ITEM_timeRegister] DEFAULT getdate() FOR [timeRegister]
GO
GO

-- ==== 5_CreateTable_RENTAL_ITEM_LIST.sql ====
USE [KN_online]
GO

CREATE TABLE [RENTAL_ITEM_LIST] (
	[nRentalIndex] int NOT NULL,
	[nItemIndex] int NOT NULL,
	[sDurability] smallint NOT NULL,
	[nSerialNumber] bigint NOT NULL,
	[byRegType] tinyint NOT NULL,
	[byItemType] tinyint NOT NULL,
	[byClass] tinyint NOT NULL,
	[sRentalTime] smallint NOT NULL,
	[nRentalMoney] int NOT NULL,
	[strLenderCharID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strLenderAcID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strBorrowerCharID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strBorrowerAcID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[timeLender] smalldatetime,
	[timeRegister] smalldatetime NOT NULL
)
GO
ALTER TABLE [RENTAL_ITEM_LIST] ADD CONSTRAINT [DF_RENTAL_ITEM_LIST_sDurability] DEFAULT 0 FOR [sDurability]
GO
ALTER TABLE [RENTAL_ITEM_LIST] ADD CONSTRAINT [DF_RENTAL_ITEM_LIST_byRegType] DEFAULT 0 FOR [byRegType]
GO
ALTER TABLE [RENTAL_ITEM_LIST] ADD CONSTRAINT [DF_RENTAL_ITEM_LIST_timeRegister] DEFAULT getdate() FOR [timeRegister]
GO
GO

-- ==== 5_CreateTable_SERVER_RESOURCE.sql ====
USE [KN_online]
GO

CREATE TABLE [SERVER_RESOURCE] (
	[nResourceID] int NOT NULL,
	[strName] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strResource] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL
	CONSTRAINT [PK_SERVER_RESOURCE] PRIMARY KEY CLUSTERED ([nResourceID])
)
GO
GO

-- ==== 5_CreateTable_START_POSITION.sql ====
USE [KN_online]
GO

CREATE TABLE [START_POSITION] (
	[ZoneID] smallint NOT NULL,
	[sKarusX] smallint NOT NULL,
	[sKarusZ] smallint NOT NULL,
	[sElmoradX] smallint NOT NULL,
	[sElmoradZ] smallint NOT NULL,
	[bRangeX] tinyint NOT NULL,
	[bRangeZ] tinyint NOT NULL,
	[sKarusGateX] smallint NOT NULL,
	[sKarusGateZ] smallint NOT NULL,
	[sElmoGateX] smallint NOT NULL,
	[sElmoGateZ] smallint NOT NULL
	CONSTRAINT [PK_START_POSITION] PRIMARY KEY CLUSTERED ([ZoneID])
)
GO
GO

-- ==== 5_CreateTable_TB_USER.sql ====
USE [KN_online]
GO

CREATE TABLE [TB_USER] (
	[strAccountID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strPasswd] varchar(13) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strSocNo] varchar(20) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strEmail] varchar(250) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strAuthority] tinyint NOT NULL,
	[PremiumExpire] datetime NOT NULL
	CONSTRAINT [PK_TB_USER] PRIMARY KEY CLUSTERED ([strAccountID])
)
GO
ALTER TABLE [TB_USER] ADD CONSTRAINT [DF_TB_USER_strSocNo] DEFAULT '' FOR [strSocNo]
GO
ALTER TABLE [TB_USER] ADD CONSTRAINT [DF_TB_USER_strEmail] DEFAULT '' FOR [strEmail]
GO
ALTER TABLE [TB_USER] ADD CONSTRAINT [DF_TB_USER_strAuthority] DEFAULT 1 FOR [strAuthority]
GO
ALTER TABLE [TB_USER] ADD CONSTRAINT [DF_TB_USER_PremiumExpire] DEFAULT getdate()+(3) FOR [PremiumExpire]
GO
GO

-- ==== 5_CreateTable_USERDATA.sql ====
USE [KN_online]
GO

CREATE TABLE [USERDATA] (
	[strUserId] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[Nation] tinyint NOT NULL,
	[Race] tinyint NOT NULL,
	[Class] smallint NOT NULL,
	[HairColor] tinyint NOT NULL,
	[Rank] tinyint NOT NULL,
	[Title] tinyint NOT NULL,
	[Level] tinyint NOT NULL,
	[Exp] int NOT NULL,
	[Loyalty] int NOT NULL,
	[Face] tinyint NOT NULL,
	[City] tinyint NOT NULL,
	[Knights] smallint NOT NULL,
	[Fame] tinyint NOT NULL,
	[Hp] smallint NOT NULL,
	[Mp] smallint NOT NULL,
	[Sp] smallint NOT NULL,
	[Strong] tinyint NOT NULL,
	[Sta] tinyint NOT NULL,
	[Dex] tinyint NOT NULL,
	[Intel] tinyint NOT NULL,
	[Cha] tinyint NOT NULL,
	[Authority] tinyint NOT NULL,
	[Points] tinyint NOT NULL,
	[Gold] int NOT NULL,
	[Zone] tinyint NOT NULL,
	[Bind] smallint,
	[PX] int NOT NULL,
	[PZ] int NOT NULL,
	[PY] int NOT NULL,
	[dwTime] int NOT NULL,
	[strSkill] varchar(10) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strItem] varchar(400) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strSerial] varchar(400) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[sQuestCount] smallint NOT NULL,
	[strQuest] varchar(400) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[MannerPoint] int NOT NULL,
	[LoyaltyMonthly] int NOT NULL,
	[CreateTime] smalldatetime NOT NULL,
	[UpdateTime] smalldatetime
	CONSTRAINT [PK_USERDATA] PRIMARY KEY CLUSTERED ([strUserId])
)
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Nation] DEFAULT 0 FOR [Nation]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Race] DEFAULT 1 FOR [Race]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Class] DEFAULT 0 FOR [Class]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_HairColor] DEFAULT 0 FOR [HairColor]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Rank] DEFAULT 0 FOR [Rank]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Title] DEFAULT 0 FOR [Title]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Level] DEFAULT 1 FOR [Level]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Exp] DEFAULT 5 FOR [Exp]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Loyalty] DEFAULT 500 FOR [Loyalty]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Face] DEFAULT 0 FOR [Face]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_City] DEFAULT 0 FOR [City]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Knights] DEFAULT 0 FOR [Knights]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Fame] DEFAULT 0 FOR [Fame]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Hp] DEFAULT 100 FOR [Hp]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Mp] DEFAULT 100 FOR [Mp]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Sp] DEFAULT 100 FOR [Sp]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Strong] DEFAULT 0 FOR [Strong]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Sta] DEFAULT 0 FOR [Sta]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Dex] DEFAULT 0 FOR [Dex]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Intel] DEFAULT 0 FOR [Intel]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Cha] DEFAULT 0 FOR [Cha]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Authority] DEFAULT 1 FOR [Authority]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Points] DEFAULT 0 FOR [Points]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Gold] DEFAULT 50000 FOR [Gold]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_Zone] DEFAULT 1 FOR [Zone]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_PX] DEFAULT 268100 FOR [PX]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_PZ] DEFAULT 131000 FOR [PZ]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_PY] DEFAULT 0 FOR [PY]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_dwTime] DEFAULT 0 FOR [dwTime]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_strSkill] DEFAULT 0x00 FOR [strSkill]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_sQuestCount] DEFAULT 0 FOR [sQuestCount]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_MannerPoint] DEFAULT 0 FOR [MannerPoint]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_LoyaltyMonthly] DEFAULT 0 FOR [LoyaltyMonthly]
GO
ALTER TABLE [USERDATA] ADD CONSTRAINT [DF_USERDATA_CreateTime] DEFAULT getdate() FOR [CreateTime]
GO
GO

-- ==== 5_CreateTable_USERDATA_SKILLSHORTCUT.sql ====
USE [KN_online]
GO

CREATE TABLE [USERDATA_SKILLSHORTCUT] (
	[strCharID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[nCount] smallint NOT NULL,
	[strSkillData] varchar(260) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL
	CONSTRAINT [PK_USERDATA_SKILLSHORTCUT] PRIMARY KEY CLUSTERED ([strCharID])
)
GO
ALTER TABLE [USERDATA_SKILLSHORTCUT] ADD CONSTRAINT [DF_USERDATA_SKILLSHORTCUT_strCharID] DEFAULT '' FOR [strCharID]
GO
ALTER TABLE [USERDATA_SKILLSHORTCUT] ADD CONSTRAINT [DF_USERDATA_SKILLSHORTCUT_nCount] DEFAULT 0 FOR [nCount]
GO
ALTER TABLE [USERDATA_SKILLSHORTCUT] ADD CONSTRAINT [DF_USERDATA_SKILLSHORTCUT_strSkillData] DEFAULT 0x00 FOR [strSkillData]
GO
GO

-- ==== 5_CreateTable_USER_EDITOR.sql ====
USE [KN_online]
GO

CREATE TABLE [USER_EDITOR] (
	[strCharID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strAccountID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strOpID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strOpIP] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strOldUserValue] char(600) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strNewUserValue] char(600) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strOldUserSkill] char(10) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strNewUserSkill] char(10) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strOldUserItem] char(400) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strNewUserItem] char(400) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strOldWHValue] char(100) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strNewWHValue] char(100) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strOldWHItem] char(1600) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strNewWHItem] char(1600) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[EditorTime] smalldatetime NOT NULL
)
GO
ALTER TABLE [USER_EDITOR] ADD CONSTRAINT [DF_USER_EDITOR_EditorTime] DEFAULT getdate() FOR [EditorTime]
GO
GO

-- ==== 5_CreateTable_USER_EDITOR_ITEM.sql ====
USE [KN_online]
GO

CREATE TABLE [USER_EDITOR_ITEM] (
	[strCharID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strAccountID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strOpID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strOpIP] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[sDBIndex] smallint NOT NULL,
	[sPos] smallint NOT NULL,
	[byType] tinyint NOT NULL,
	[nItemID1] int NOT NULL,
	[nItemID2] int NOT NULL,
	[UpdateTime] smalldatetime
)
GO
GO

-- ==== 5_CreateTable_USER_KNIGHTS_RANK.sql ====
USE [KN_online]
GO

CREATE TABLE [USER_KNIGHTS_RANK] (
	[shIndex] smallint NOT NULL,
	[strName] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strElmoUserID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strElmoKnightsName] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[nElmoLoyalty] int,
	[strKarusUserID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strKarusKnightsName] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[nKarusLoyalty] int,
	[nMoney] int NOT NULL
	CONSTRAINT [PK_USER_KNIGHTS_RANK] PRIMARY KEY CLUSTERED ([shIndex])
)
GO
GO

-- ==== 5_CreateTable_USER_PERSONAL_RANK.sql ====
USE [KN_online]
GO

CREATE TABLE [USER_PERSONAL_RANK] (
	[nRank] smallint NOT NULL,
	[strPosition] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[nElmoUP] smallint NOT NULL,
	[strElmoUserID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[nElmoLoyaltyMonthly] int,
	[nElmoCheck] int NOT NULL,
	[nKarusUP] smallint NOT NULL,
	[strKarusUserID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[nKarusLoyaltyMonthly] int,
	[nKarusCheck] int NOT NULL,
	[nSalary] int NOT NULL,
	[UpdateDate] smalldatetime NOT NULL
	CONSTRAINT [PK_USER_PERSONAL_RANK] PRIMARY KEY CLUSTERED ([nRank])
)
GO
ALTER TABLE [USER_PERSONAL_RANK] ADD CONSTRAINT [DF_USER_PERSONAL_RANK_nElmoCheck] DEFAULT 0 FOR [nElmoCheck]
GO
ALTER TABLE [USER_PERSONAL_RANK] ADD CONSTRAINT [DF_USER_PERSONAL_RANK_nKarusCheck] DEFAULT 0 FOR [nKarusCheck]
GO
GO

-- ==== 5_CreateTable_USER_RENTAL_ITEM.sql ====
USE [KN_online]
GO

CREATE TABLE [USER_RENTAL_ITEM] (
	[strUserID] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strAccountID] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[byRentalType] tinyint NOT NULL,
	[byRegType] tinyint NOT NULL,
	[nRentalIndex] int NOT NULL,
	[nItemIndex] int NOT NULL,
	[sDurability] smallint NOT NULL,
	[nSerialNumber] bigint NOT NULL,
	[nRentalMoney] int NOT NULL,
	[sRentalTime] smallint NOT NULL,
	[sDuringTime] smallint NOT NULL,
	[timeRental] smalldatetime,
	[timeRegister] smalldatetime
)
GO
ALTER TABLE [USER_RENTAL_ITEM] ADD CONSTRAINT [DF_USER_RENTAL_ITEM_byRegType] DEFAULT 0 FOR [byRegType]
GO
ALTER TABLE [USER_RENTAL_ITEM] ADD CONSTRAINT [DF_USER_RENTAL_ITEM_sDurability] DEFAULT 0 FOR [sDurability]
GO
ALTER TABLE [USER_RENTAL_ITEM] ADD CONSTRAINT [DF_USER_RENTAL_ITEM_timeRegister] DEFAULT getdate() FOR [timeRegister]
GO
GO

-- ==== 5_CreateTable_USER_SAVED_MAGIC.sql ====
USE [KN_online]
GO

CREATE TABLE [USER_SAVED_MAGIC] (
	[strCharID] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[nSkill1] int NOT NULL,
	[nDuring1] smallint NOT NULL,
	[nSkill2] int NOT NULL,
	[nDuring2] smallint NOT NULL,
	[nSkill3] int NOT NULL,
	[nDuring3] smallint NOT NULL,
	[nSkill4] int NOT NULL,
	[nDuring4] smallint NOT NULL,
	[nSkill5] int NOT NULL,
	[nDuring5] smallint NOT NULL,
	[nSkill6] int NOT NULL,
	[nDuring6] smallint NOT NULL,
	[nSkill7] int NOT NULL,
	[nDuring7] smallint NOT NULL,
	[nSkill8] int NOT NULL,
	[nDuring8] smallint NOT NULL,
	[nSkill9] int NOT NULL,
	[nDuring9] smallint NOT NULL,
	[nSkill10] int NOT NULL,
	[nDuring10] smallint NOT NULL
	CONSTRAINT [PK_USER_SAVED_MAGIC] PRIMARY KEY CLUSTERED ([strCharID])
)
GO
GO

-- ==== 5_CreateTable_VERSION.sql ====
USE [KN_online]
GO

CREATE TABLE [VERSION] (
	[sVersion] smallint NOT NULL,
	[strFileName] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strCompressName] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[sHistoryVersion] smallint NOT NULL
	CONSTRAINT [PK_VERSION] PRIMARY KEY CLUSTERED ([sVersion])
)
GO
GO

-- ==== 5_CreateTable_WAREHOUSE.sql ====
USE [KN_online]
GO

CREATE TABLE [WAREHOUSE] (
	[strAccountID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[nMoney] int NOT NULL,
	[dwTime] int NOT NULL,
	[WarehouseData] varchar(1600) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strSerial] varchar(1600) COLLATE SQL_Latin1_General_CP1_CI_AS
	CONSTRAINT [PK_WAREHOUSE] PRIMARY KEY CLUSTERED ([strAccountID])
)
GO
ALTER TABLE [WAREHOUSE] ADD CONSTRAINT [DF_WAREHOUSE_nMoney] DEFAULT 0 FOR [nMoney]
GO
ALTER TABLE [WAREHOUSE] ADD CONSTRAINT [DF_WAREHOUSE_dwTime] DEFAULT 0 FOR [dwTime]
GO
GO

-- ==== 5_CreateTable_WEBPAGE_ADDRESS.sql ====
USE [KN_online]
GO

CREATE TABLE [WEBPAGE_ADDRESS] (
	[nIndex] int NOT NULL,
	[strWebPageAddress] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL
	CONSTRAINT [PK_WEBPAGE_ADDRESS] PRIMARY KEY CLUSTERED ([nIndex])
)
GO
GO

-- ==== 5_CreateTable_WEB_ITEMMALL.sql ====
USE [KN_online]
GO

CREATE TABLE [WEB_ITEMMALL] (
	[strAccountID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strCharID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[ServerNo] smallint NOT NULL,
	[ItemID] int NOT NULL,
	[ItemCount] smallint NOT NULL,
	[BuyTime] smalldatetime NOT NULL,
	[img_file_name] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strItemName] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[price] int,
	[pay_type] int
)
GO
ALTER TABLE [WEB_ITEMMALL] ADD CONSTRAINT [DF_WEB_ITEMMALL_ItemCount] DEFAULT 1 FOR [ItemCount]
GO
ALTER TABLE [WEB_ITEMMALL] ADD CONSTRAINT [DF_WEB_ITEMMALL_BuyTime] DEFAULT getdate() FOR [BuyTime]
GO
GO

-- ==== 5_CreateTable_WEB_ITEMMALL_LOG.sql ====
USE [KN_online]
GO

CREATE TABLE [WEB_ITEMMALL_LOG] (
	[strAccountID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[strCharID] varchar(21) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[ServerNo] smallint NOT NULL,
	[ItemID] int NOT NULL,
	[ItemCount] smallint NOT NULL,
	[BuyTime] smalldatetime NOT NULL,
	[img_file_name] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[strItemName] varchar(100) COLLATE SQL_Latin1_General_CP1_CI_AS,
	[price] int,
	[pay_type] int
)
GO
ALTER TABLE [WEB_ITEMMALL_LOG] ADD CONSTRAINT [DF_WEB_ITEMMALL_LOG_BuyTime] DEFAULT getdate() FOR [BuyTime]
GO
GO

-- ==== 5_CreateTable_ZONE_INFO.sql ====
USE [KN_online]
GO

CREATE TABLE [ZONE_INFO] (
	[ServerNo] tinyint NOT NULL,
	[ZoneNo] smallint NOT NULL,
	[strZoneName] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS NOT NULL,
	[InitX] int NOT NULL,
	[InitZ] int NOT NULL,
	[InitY] int NOT NULL,
	[Type] tinyint NOT NULL,
	[RoomEvent] tinyint NOT NULL,
	[bz] varchar(50) COLLATE SQL_Latin1_General_CP1_CI_AS
	CONSTRAINT [PK_ZONE_INFO] PRIMARY KEY CLUSTERED ([ZoneNo])
)
GO
GO
