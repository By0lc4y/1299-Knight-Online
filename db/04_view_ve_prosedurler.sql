USE [KN_online]
GO
SET NOCOUNT ON
GO

-- ==== 7_CreateView_ACCOUNT_CHAR_VIEW.sql ====
/****** Object:  View dbo.ACCOUNT_CHAR_VIEW    Script Date: 6/6/2006 6:03:32 PM ******/
CREATE VIEW [ACCOUNT_CHAR_VIEW]
AS SELECT [dbo].[ACCOUNT_CHAR].[strAccountID]
FROM [dbo].[ACCOUNT_CHAR]
GO

-- ==== 8_CreateStoredProc_ACCOUNT_LOGIN.sql ====
CREATE PROCEDURE [ACCOUNT_LOGIN]
	@AccountID	varchar(21),
	@Password	varchar(13),
	@nRet		smallint	OUTPUT
AS
DECLARE @Nation tinyint, @CharNum smallint, @pwd varchar(13)
SELECT @pwd = strPasswd FROM TB_USER WHERE strAccountID = @AccountID AND strAuthority != 255
IF @@ROWCOUNT = 0 OR @pwd != @Password 
BEGIN
	SET @nRet = 0
	RETURN
END

SELECT @Nation = bNation, @CharNum = bCharNum FROM ACCOUNT_CHAR WHERE strAccountID = @AccountID
IF @@ROWCOUNT = 0 OR @CharNum = 0
	SET @nRet = 1
ELSE 
	SET @nRet = @Nation+1
GO

-- ==== 8_CreateStoredProc_ACCOUNT_LOGOUT.sql ====
CREATE PROCEDURE [ACCOUNT_LOGOUT]
@AccountID	varchar(21),
@LogoutCode int,
@nRet		smallint	OUTPUT,
@nRet2 smallint OUTPUT
AS
DELETE FROM CURRENTUSER WHERE strAccountID = @AccountID
SET @nRet = 1
SET @nRet2 = 1
GO

-- ==== 8_CreateStoredProc_CHANGE_CASTLE_COMMERCE.sql ====
/****** Object:  Stored Procedure dbo.CHANGE_CASTLE_COMMERCE    Script Date: 6/6/2006 6:03:33 PM ******/
-- sungyong 2003.8.4 create
CREATE PROCEDURE [dbo].[CHANGE_CASTLE_COMMERCE]
@sCastleIndex		smallint,
@byType		tinyint,
@nMoradonTariff	int,
@nDellosTariff		int,
@nMoney		int,
@strACID		varchar(21), 
@strCharID		varchar(21)

AS

if @byType = 2  -- 세금징수 / tax collection
BEGIN
	UPDATE KNIGHTS_SIEGE_WARFARE SET nMoradonTax = @nMoradonTariff, nDellosTax = @nDellosTariff WHERE sCastleIndex = @sCastleIndex

	INSERT INTO DELLOS_TAX ( strAccountID, strCharID, nTax, nUserMoney  ) 
	VALUES	 (@strACID, @strCharID, @nMoradonTariff+@nDellosTariff, @nMoney )
END
if @byType = 4	 -- moradon
	UPDATE KNIGHTS_SIEGE_WARFARE SET sMoradonTariff = @nMoradonTariff WHERE sCastleIndex = @sCastleIndex
if @byType = 5	 -- delos
	UPDATE KNIGHTS_SIEGE_WARFARE SET sDellosTariff = @nMoradonTariff WHERE sCastleIndex = @sCastleIndex
if @byType = 6	 -- dungeon
	UPDATE KNIGHTS_SIEGE_WARFARE SET nDungeonCharge = @nMoradonTariff WHERE sCastleIndex = @sCastleIndex
if @byType = 7	 -- tax update
BEGIN
	UPDATE KNIGHTS_SIEGE_WARFARE SET nMoradonTax = @nMoradonTariff, nDellosTax = @nDellosTariff WHERE sCastleIndex = @sCastleIndex
END
GO

-- ==== 8_CreateStoredProc_CHANGE_COPY_SERIAL_ITEM.sql ====
/****** Object:  Stored Procedure dbo.CHANGE_COPY_SERIAL_ITEM    Script Date: 6/6/2006 6:03:34 PM ******/
CREATE PROCEDURE [CHANGE_COPY_SERIAL_ITEM]
AS
EXEC CHANGE_COPY_SERIAL_ITEM_TABLE
EXEC CHANGE_COPY_SERIAL_ITEM_DATA
GO

-- ==== 8_CreateStoredProc_CHANGE_COPY_SERIAL_ITEM_TABLE.sql ====
/****** Object:  Stored Procedure dbo.CHANGE_COPY_SERIAL_ITEM_TABLE    Script Date: 6/6/2006 6:03:32 PM ******/
CREATE PROCEDURE 
[dbo].[CHANGE_COPY_SERIAL_ITEM_TABLE]
AS

ALTER TABLE COPY_SERIAL_ITEM 
ADD nItemSerial BIGINT

ALTER TABLE COPY_SERIAL_ITEM 
ADD nItemNum INT

ALTER TABLE COPY_SERIAL_ITEM 
ADD strItemName VARCHAR(50)

ALTER TABLE COPY_SERIAL_ITEM 
ADD sIndex INT IDENTITY
GO

-- ==== 8_CreateStoredProc_CHANGE_KNIGHTS_CAPE.sql ====
/****** Object:  Stored Procedure dbo.CHANGE_KNIGHTS_CAPE    Script Date: 6/6/2006 6:03:32 PM ******/

-- created by sungyong 2003.08.01

CREATE PROCEDURE [CHANGE_KNIGHTS_CAPE]
@KnightsIndex	smallint,
@CapeIndex	smallint

AS

UPDATE KNIGHTS SET sCape  = @CapeIndex WHERE IDNum = @KnightsIndex
GO

-- ==== 8_CreateStoredProc_CHECK_KNIGHTS.sql ====
/****** Object:  Stored Procedure dbo.CHECK_KNIGHTS    Script Date: 6/6/2006 6:03:32 PM ******/

CREATE PROCEDURE [CHECK_KNIGHTS]
AS

SET NOCOUNT ON
DECLARE @KnightsIndex smallint
DECLARE job1 CURSOR FOR

SELECT IDNum FROM KNIGHTS

OPEN job1
FETCH NEXT FROM job1
INTO @KnightsIndex
WHILE @@fetch_status = 0 
BEGIN
	DECLARE @ROW INT

	SELECT @ROW = Members FROM [KNIGHTS] WHERE [IDNum] = @KnightsIndex
	IF @ROW = 1
	BEGIN
		BEGIN TRAN
			DELETE FROM KNIGHTS WHERE IDNum = @knightsindex
			
			IF @@ERROR <> 0
				BEGIN
					ROLLBACK TRAN
				END
			ELSE
				BEGIN
					UPDATE USERDATA SET Knights = 0, Fame = 0 WHERE Knights = @knightsindex
					DELETE FROM KNIGHTS_USER WHERE [sIDNum] = @KnightsIndex
				END
		COMMIT TRAN
	END
	
	FETCH NEXT FROM job1
	INTO @KnightsIndex
END
CLOSE job1
DEALLOCATE job1
SET NOCOUNT OFF
GO

-- ==== 8_CreateStoredProc_CLAIM_USER_RANK_STIPEND.sql ====
-- Attempts to update the claim status for USER_KNIGHTS_RANK/USER_PERSONAL_RANK
CREATE PROCEDURE [CLAIM_USER_RANK_STIPEND]
    -- Possible return values:
    -- 0:   Valid request, claim status updated
    -- 1:   Valid request, but stipend has already been claimed.  Update cache record
    -- 2:   Request data doesn't match database, reload cache
    -- 255: Invalid inputs or unexpected error
    @nRet   tinyint OUTPUT,

    -- 0: USER_KNIGHTS_RANK
    -- 1: USER_PERSONAL_RANK
    @type   tinyint,
    @rank   tinyint,
    @nation tinyint,
    @charId varchar(21)
AS

DECLARE @isClaimed tinyint,
        @rankHolder varchar(21)

-- Validate Inputs
-- Type value is 0 or 1
-- Rank value is 1-100
-- Nation value is 1 or 2
IF @type NOT IN (0, 1) OR
   @rank > 100 OR @rank = 0 OR
   @nation NOT IN (1, 2)
BEGIN
    SET @nRet = 255
    RETURN
END

-- Begin TP fence
BEGIN TRAN

IF @type = 0
BEGIN
    SELECT
        @isClaimed = IIF(@nation = 1, isClaimedKarus, isClaimedElmo),
        @rankHolder = IIF(@nation = 1, strKarusUserID, strElmoUserID)
    FROM USER_KNIGHTS_RANK
    WHERE
        shIndex = @rank
END
ELSE
BEGIN
    SELECT
        @isClaimed = IIF(@nation = 1, isClaimedKarus, isClaimedElmo),
        @rankHolder = IIF(@nation = 1, strKarusUserID, strElmoUserID)
    FROM USER_PERSONAL_RANK
    WHERE
        nRank = @rank
END

-- Ebenezer cache out of sync
IF @rankHolder != @charId
BEGIN
    ROLLBACK TRAN
    SET @nRet = 2
    RETURN
END

-- Stipend already claimed
IF @isClaimed = 1
BEGIN
    ROLLBACK TRAN
    SET @nRet = 1
    RETURN
END

-- Valid request, mark as claimed
IF @nation = 1
    IF @type = 0
        UPDATE USER_KNIGHTS_RANK SET isClaimedKarus = 1 WHERE shIndex = @rank
    ELSE
        UPDATE USER_PERSONAL_RANK SET isClaimedKarus = 1 WHERE nRank = @rank
ELSE
    IF @type = 0
        UPDATE USER_KNIGHTS_RANK SET isClaimedElmo = 1 WHERE shIndex = @rank
    ELSE
        UPDATE USER_PERSONAL_RANK SET isClaimedElmo = 1 WHERE nRank = @rank

-- Generic error catch
IF @@ERROR <> 0
BEGIN
    ROLLBACK TRAN
    SET @nRet = 255
    RETURN
END

COMMIT TRAN
SET @nRet =  0
GO

-- ==== 8_CreateStoredProc_CLEAR_REMAIN_USERS.sql ====
CREATE PROCEDURE [CLEAR_REMAIN_USERS] 
@strServerIP varchar(15)
 AS
DELETE  FROM  CURRENTUSER WHERE strServerIP = @strServerIP
GO

-- ==== 8_CreateStoredProc_CREATE_KNIGHTS.sql ====
/****** Object:  Stored Procedure dbo.CREATE_KNIGHTS    Script Date: 6/6/2006 6:03:32 PM ******/

-- modify by sungyong 2002.09.27

CREATE PROCEDURE [dbo].[CREATE_KNIGHTS]

@nRet		smallint OUTPUT, 
@index 		smallint,
@nation		tinyint,
@community	tinyint,
@strName 	varchar(21), 
@strChief	varchar(21)

AS

DECLARE @Row tinyint, @knightsindex smallint, @knightsname varchar(21)
	SET @Row = 0	SET @knightsindex = 0  SET @knightsname = ''

	SELECT @Row = COUNT(*) FROM KNIGHTS WHERE IDNum = @index or  IDName = @strName
	
	IF @Row > 0 or @index = 0
	BEGIN
		SET @nRet =  3
		RETURN
	END

	--SELECT @Row = COUNT(*) FROM KNIGHTS WHERE IDName = @strName
	
	--IF @Row > 0
--	BEGIN
	--	SET @nRet =  3
		--RETURN
--	END
	
BEGIN TRAN	

	INSERT INTO KNIGHTS ( IDNum, Nation, Flag, IDName, Chief  ) 
	VALUES	 (@index, @nation, @community, @strName, @strChief )

	INSERT INTO KNIGHTS_USER ( sIDNum, strUserID  ) 
	VALUES	 (@index,  @strChief )
	
	IF @@ERROR <> 0
	BEGIN	 
		ROLLBACK TRAN 
		SET @nRet =  6
		RETURN
	END

--	UPDATE USERDATA SET Knights = @index, Fame = 1 WHERE strUserId = @strChief	-- 1 == Chief Authority
	
	IF @@ERROR <> 0
	BEGIN	 
		ROLLBACK TRAN 
		SET @nRet =  6
		RETURN
	END

COMMIT TRAN
SET @nRet =  0
GO

-- ==== 8_CreateStoredProc_CREATE_KNIGHTS2.sql ====
/****** Object:  Stored Procedure dbo.CREATE_KNIGHTS2    Script Date: 6/6/2006 6:03:32 PM ******/


CREATE PROCEDURE [dbo].[CREATE_KNIGHTS2]

@nRet		smallint OUTPUT, 
@index 		smallint OUTPUT,
@nation		tinyint,
@community	tinyint,
@strName 	varchar(21), 
@strChief	varchar(21)

AS

DECLARE @Row tinyint, @knightsindex smallint, @knightsname varchar(21)
	SET @Row = 0	SET @knightsindex = 0  SET @knightsname = ''

	SELECT @Row = COUNT(*) FROM KNIGHTS WHERE IDNum = @index
	
	IF @Row > 0 or @index = 0
	BEGIN
		SET @nRet =  1
		RETURN
	END
	
BEGIN TRAN	

	INSERT INTO KNIGHTS ( IDNum, Nation, Flag, IDName, Chief  ) 
	VALUES	 (@index, @nation, @community, @strName, @strChief )
	
	IF @@ERROR <> 0
	BEGIN	 
		ROLLBACK TRAN 
		SET @nRet =  2
		RETURN
	END

	UPDATE USERDATA SET Knights = @index, Fame = 1 WHERE strUserId = @strChief	-- 1 == Chief Authority
	
	IF @@ERROR <> 0
	BEGIN	 
		ROLLBACK TRAN 
		SET @nRet =  3
		RETURN
	END

COMMIT TRAN
SET @nRet =  0
GO

-- ==== 8_CreateStoredProc_CREATE_NEW_CHAR.sql ====
/****** Object:  Stored Procedure dbo.CREATE_NEW_CHAR    Script Date: 6/6/2006 6:03:33 PM ******/


/****** ??: ?? ???? dbo.CREATE_NEW_CHAR    ???? ??: 2002-11-14 ?? 11:18:03 ******/


-- scripted by samma
-- 2002.01.17
-- 2003.02.06 sungyong 

CREATE PROCEDURE [CREATE_NEW_CHAR]

@nRet        smallint OUTPUT, 
@AccountID     varchar(21), 
@index         tinyint,
@CharID    varchar(21),
@Race         tinyint, 
@Class     smallint, 
@Hair         tinyint,
@Face         tinyint, 
@Str         tinyint, 
@Sta         tinyint, 
@Dex         tinyint,
@Intel         tinyint, 
@Cha         tinyint

AS

DECLARE @Row tinyint, @bCharNum tinyint, @Nation tinyint, @Zone tinyint, @PosX int, @PosZ int
    SELECT @Nation = bNation, @bCharNum = bCharNum FROM ACCOUNT_CHAR WHERE strAccountID = @AccountID
    IF @bCharNum >= 3    SET @nRet =  1
    IF @Nation = 1 AND @Race > 10    SET @nRet = 2
    ELSE IF @Nation = 2 AND @Race < 10    SET @nRet = 2
    ELSE IF @Nation <>1 AND @Nation <> 2    SET @nRet = 2

    IF @nRet > 0
        RETURN
    
    SELECT @Row = COUNT(*) FROM USERDATA WHERE strUserId = @CharID
    IF @Row > 0 
    BEGIN
        SET @nRet =  3
        RETURN
    END

    --SET @Zone = @Nation
    SET @Zone=21
    SELECT @PosX = InitX, @PosZ = InitZ  FROM ZONE_INFO WHERE ZoneNo = @Zone
    

BEGIN TRAN    
    IF @index = 0
        UPDATE ACCOUNT_CHAR SET strCharID1 = @CharID, bCharNum = bCharNum + 1 WHERE strAccountID = @AccountID AND strCharID1 IS NULL
    ELSE IF @index = 1
        UPDATE ACCOUNT_CHAR SET strCharID2 = @CharID, bCharNum = bCharNum + 1 WHERE strAccountID = @AccountID AND strCharID2 IS NULL
    ELSE IF @index = 2
        UPDATE ACCOUNT_CHAR SET strCharID3 = @CharID, bCharNum = bCharNum + 1 WHERE strAccountID = @AccountID AND strCharID3 IS NULL
        
    IF ((SELECT bCharNum FROM ACCOUNT_CHAR WHERE strAccountID = @AccountID) != @bCharNum + 1)
    BEGIN     
        ROLLBACK TRAN 
        SET @nRet =  4
        RETURN
	END
    
    INSERT INTO USERDATA (strUserId, Nation, Race, Class, HairColor, Face, Strong, Sta, Dex, Intel, Cha, Zone, PX, PZ ) 
    VALUES     (@CharID, @Nation, @Race, @Class, @Hair, @Face, @Str, @Sta, @Dex, @Intel, @Cha, @Zone, @PosX, @PosZ )
    
   
    IF @@ERROR <> 0
    BEGIN     
        ROLLBACK TRAN 
        SET @nRet =  4
        RETURN
    END
    
COMMIT TRAN
SET @nRet =  0
GO

-- ==== 8_CreateStoredProc_DELETE_FRIEND_LIST.sql ====
/****** Object:  Stored Procedure dbo.DELETE_FRIEND_LIST    Script Date: 6/6/2006 6:03:33 PM ******/


-- Create by Samma
-- 2003.08.22

CREATE PROCEDURE [dbo].[DELETE_FRIEND_LIST]

@strUserID	varchar(21),
@strFriend	varchar(21),
@nRet		smallint OUTPUT

AS

DECLARE @strFriend1 varchar(21), @strFriend2 varchar(21), @strFriend3 varchar(21), @strFriend4 varchar(21), @strFriend5 varchar(21), @strFriend6 varchar(21)
DECLARE @strFriend7 varchar(21), @strFriend8 varchar(21), @strFriend9 varchar(21), @strFriend10 varchar(21), @strFriend11 varchar(21), @strFriend12 varchar(21)
DECLARE @strFriend13 varchar(21), @strFriend14 varchar(21), @strFriend15 varchar(21), @strFriend16 varchar(21), @strFriend17 varchar(21), @strFriend18 varchar(21)
DECLARE @strFriend19 varchar(21), @strFriend20 varchar(21), @strFriend21 varchar(21), @strFriend22 varchar(21), @strFriend23 varchar(21), @strFriend24 varchar(21) 

SELECT  @strFriend1 = strFriend1, @strFriend2 = strFriend2,@strFriend3 = strFriend3,@strFriend4 = strFriend4,
	@strFriend5 = strFriend5, @strFriend6 = strFriend6,@strFriend7 = strFriend7,@strFriend8 = strFriend8,
	@strFriend9 = strFriend9, @strFriend10 = strFriend10,@strFriend11 = strFriend11,@strFriend12 = strFriend12,
	@strFriend13 = strFriend13, @strFriend14 = strFriend14,@strFriend15 = strFriend15,@strFriend16 = strFriend16,
	@strFriend17 = strFriend17, @strFriend18 = strFriend18,@strFriend19 = strFriend19,@strFriend20 = strFriend20,
	@strFriend21 = strFriend21, @strFriend22 = strFriend22,@strFriend23 = strFriend23,@strFriend24 = strFriend24  From FRIEND_LIST WHERE strUserID = @strUserID

IF @@rowcount = 0
BEGIN
	SET @nRet = 1	-- fail
	RETURN
END

ELSE
BEGIN
	IF @strFriend1 = @strFriend
		UPDATE FRIEND_LIST SET strFriend1= null WHERE strUserID = @strUserID
	ELSE IF @strFriend2 = @strFriend
		UPDATE FRIEND_LIST SET strFriend2 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend3 = @strFriend
		UPDATE FRIEND_LIST SET strFriend3 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend4 = @strFriend
		UPDATE FRIEND_LIST SET strFriend4 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend5 = @strFriend
		UPDATE FRIEND_LIST SET strFriend5 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend6 = @strFriend
		UPDATE FRIEND_LIST SET strFriend6 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend7 = @strFriend
		UPDATE FRIEND_LIST SET strFriend7 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend8 = @strFriend
		UPDATE FRIEND_LIST SET strFriend8 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend9 = @strFriend
		UPDATE FRIEND_LIST SET strFriend9 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend10 = @strFriend
		UPDATE FRIEND_LIST SET strFriend10 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend11 = @strFriend
		UPDATE FRIEND_LIST SET strFriend11 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend12 = @strFriend
		UPDATE FRIEND_LIST SET strFriend12 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend13 = @strFriend
		UPDATE FRIEND_LIST SET strFriend13 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend14 = @strFriend
		UPDATE FRIEND_LIST SET strFriend14 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend15 = @strFriend
		UPDATE FRIEND_LIST SET strFriend15 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend16 = @strFriend
		UPDATE FRIEND_LIST SET strFriend16 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend17 = @strFriend
		UPDATE FRIEND_LIST SET strFriend17 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend18 = @strFriend
		UPDATE FRIEND_LIST SET strFriend18 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend19 = @strFriend
		UPDATE FRIEND_LIST SET strFriend19 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend20 = @strFriend
		UPDATE FRIEND_LIST SET strFriend20 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend21 = @strFriend
		UPDATE FRIEND_LIST SET strFriend21 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend22 = @strFriend
		UPDATE FRIEND_LIST SET strFriend22 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend23 = @strFriend
		UPDATE FRIEND_LIST SET strFriend23 = null WHERE strUserID = @strUserID
	ELSE IF @strFriend24 = @strFriend
		UPDATE FRIEND_LIST SET strFriend24 = null WHERE strUserID = @strUserID
	ELSE
	BEGIN
		SET @nRet = 2
		RETURN
	END
	
	IF @@error <> 0
		SET @nRet = 1
	ELSE
		SET @nRet = 0

END
GO

-- ==== 8_CreateStoredProc_DELETE_KNIGHTS.sql ====
/****** Object:  Stored Procedure dbo.DELETE_KNIGHTS    Script Date: 6/6/2006 6:03:32 PM ******/


CREATE PROCEDURE [dbo].[DELETE_KNIGHTS]
@nRet			smallint OUTPUT,
@knightsindex		smallint
AS

DECLARE @Row	tinyint, @Knights smallint, @Fame tinyint, @UserID varchar(21)
		SET @Row = 0 SET @Knights = 0 SET @Fame = 0 SET @UserID = ''


-- sungyong modify
SELECT @Row = COUNT(*) FROM KNIGHTS WHERE IDNum = @knightsindex
	IF @Row = 0
	BEGIN
		SET @nRet = 7
		RETURN
	END

BEGIN TRAN

	DELETE FROM KNIGHTS WHERE IDNum = @knightsindex
	DELETE FROM KNIGHTS_USER WHERE sIDNum = @knightsindex

	IF @@ERROR <> 0
	BEGIN
		ROLLBACK TRAN
		SET @nRet = 7
		RETURN 
	END

	-- UPDATE USERDATA SET Knights = 0, Fame = 0 WHERE Knights = @knightsindex

COMMIT TRAN
SET @nRet = 0
GO

-- ==== 8_CreateStoredProc_EDITER_KNIGHTS.sql ====
/****** Object:  Stored Procedure dbo.EDITER_KNIGHTS    Script Date: 6/6/2006 6:03:32 PM ******/

-- Create sungyong

CREATE PROCEDURE [EDITER_KNIGHTS]
AS

SET NOCOUNT ON
DECLARE @KnightsIndex smallint
DECLARE job1 CURSOR FOR

SELECT IDNum FROM KNIGHTS

OPEN job1
FETCH NEXT FROM job1
INTO @KnightsIndex
WHILE @@fetch_status = 0 
BEGIN
	DECLARE @LEVEL INT
	DECLARE @ROW INT
	SET @LEVEL = 0

	SELECT @ROW = COUNT([strUserId]) FROM [USERDATA] WHERE Knights = @KnightsIndex
	IF @ROW <> 0
		BEGIN
			UPDATE KNIGHTS SET [Members]=@Row WHERE IDNum = @KnightsIndex
		END
	ELSE
		BEGIN
			DELETE FROM KNIGHTS WHERE IDNum = @knightsindex
		ENd
	
	FETCH NEXT FROM job1
	INTO @KnightsIndex
END
CLOSE job1
DEALLOCATE job1
SET NOCOUNT OFF
GO

-- ==== 8_CreateStoredProc_EXEC_KNIGHTS_USER.sql ====
/****** Object:  Stored Procedure dbo.EXEC_KNIGHTS_USER    Script Date: 6/6/2006 6:03:32 PM ******/

-- create by sungyong 2002.09.16

CREATE PROCEDURE [dbo].[EXEC_KNIGHTS_USER]
AS

SET NOCOUNT ON
DECLARE @strUserID varchar(21)
DECLARE @KnightsIndex smallint
DECLARE job1 CURSOR FOR

SELECT strUserID, Knights FROM USERDATA

OPEN job1
FETCH NEXT FROM job1
INTO @strUserID, @KnightsIndex
WHILE @@fetch_status = 0 
BEGIN
	IF @KnightsIndex <> 0
		BEGIN
			IF @KnightsIndex <> -1
			INSERT INTO KNIGHTS_USER ( sIDNum, strUserID ) VALUES (@KnightsIndex, @strUserID )
		END
	
	FETCH NEXT FROM job1
	INTO @strUserID, @KnightsIndex
END
CLOSE job1
DEALLOCATE job1
SET NOCOUNT OFF
GO

-- ==== 8_CreateStoredProc_GIVE_PREMIUM.sql ====
CREATE PROCEDURE [GIVE_PREMIUM]
        @strAccountID varchar(50),
        @strUserID varchar(50),
        @days int
AS
-- Declarations.
DECLARE @currentDays int, @lastDate datetime, @dateDiff int
BEGIN
        -- If the day field is null/empty or 0 (why would we add 0 days, that's just silly!)
        IF @days IS NULL or @days = 0
        BEGIN
                -- Default the days added to 30.
                SET @days = 30
        END

        -- If the account name isn't null/empty and not equal to ''
        IF @strAccountID IS NOT NULL AND @strAccountID <> ''
        BEGIN
                -- Get the current premium expire time
                SELECT @lastDate = PremiumExpire FROM TB_USER WHERE strAccountID = @strAccountID
                
                 -- How many days differ between now and the last premium expire date
                SET @dateDiff = DateDiff(dd, getDate(), @lastDate)

                -- Check if the last premium expire date is null/empty or
                -- the days between now and the last premium expire date is below or equal to 0
                IF @lastDate IS NULL or @dateDiff <= 0
                BEGIN
                         -- We default the last premium expire date to now
                        -- Otherwise if they had existing premium
                        -- Say a month ago, it'd give them up
                        -- until now, and still be "behind" the current time.
                        SET @lastDate = getDate()
                END
                 -- Update the premium date                     
                 UPDATE TB_USER SET PremiumExpire = DateAdd(dd, @days, @lastDate) WHERE strAccountID = @strAccountID
        END
        -- Now we check if the character name is being used :P
        ELSE IF @strUserID IS NOT NULL AND @strUserID <> ''
        BEGIN
                -- Get the account ID from ACCOUNT_CHAR
                SET @strAccountID = (SELECT strAccountID FROM [KN_World]..[ACCOUNT_CHAR] WHERE strCharID1 = @strUserID or strCharID2 = @strUserID or strCharID3 = @strUserID)
                SELECT @lastDate = PremiumExpire FROM TB_USER WHERE strAccountID = @strAccountID
                SET @dateDiff = DateDiff(dd, getDate(), @lastDate)
                IF @lastDate IS NULL or @dateDiff <= 0
                BEGIN
                         SET @lastDate = getDate()
                END
                 UPDATE TB_USER SET PremiumExpire = DateAdd(dd, @days, @lastDate) WHERE strAccountID = @strAccountID
        END             
         ELSE
        BEGIN
                PRINT 'You must specify an account ID (1) or character (2) to use this procedure.'
        END
END
GO

-- ==== 8_CreateStoredProc_INSERT_FRIEND_LIST.sql ====
/****** Object:  Stored Procedure dbo.INSERT_FRIEND_LIST    Script Date: 6/6/2006 6:03:33 PM ******/


-- Create by Samma
-- 2003.08.22

CREATE PROCEDURE [dbo].[INSERT_FRIEND_LIST]

@strUserID	varchar(21),
@strFriend	varchar(21),
@nRet		smallint OUTPUT

AS

DECLARE @strFriend1 varchar(21), @strFriend2 varchar(21), @strFriend3 varchar(21), @strFriend4 varchar(21), @strFriend5 varchar(21), @strFriend6 varchar(21)
DECLARE @strFriend7 varchar(21), @strFriend8 varchar(21), @strFriend9 varchar(21), @strFriend10 varchar(21), @strFriend11 varchar(21), @strFriend12 varchar(21)
DECLARE @strFriend13 varchar(21), @strFriend14 varchar(21), @strFriend15 varchar(21), @strFriend16 varchar(21), @strFriend17 varchar(21), @strFriend18 varchar(21)
DECLARE @strFriend19 varchar(21), @strFriend20 varchar(21), @strFriend21 varchar(21), @strFriend22 varchar(21), @strFriend23 varchar(21), @strFriend24 varchar(21) 

SELECT  @strFriend1 = strFriend1, @strFriend2 = strFriend2,@strFriend3 = strFriend3,@strFriend4 = strFriend4,
	@strFriend5 = strFriend5, @strFriend6 = strFriend6,@strFriend7 = strFriend7,@strFriend8 = strFriend8,
	@strFriend9 = strFriend9, @strFriend10 = strFriend10,@strFriend11 = strFriend11,@strFriend12 = strFriend12,
	@strFriend13 = strFriend13, @strFriend14 = strFriend14,@strFriend15 = strFriend15,@strFriend16 = strFriend16,
	@strFriend17 = strFriend17, @strFriend18 = strFriend18,@strFriend19 = strFriend19,@strFriend20 = strFriend20,
	@strFriend21 = strFriend21, @strFriend22 = strFriend22,@strFriend23 = strFriend23,@strFriend24 = strFriend24  From FRIEND_LIST WHERE strUserID = @strUserID

IF @@rowcount = 0
BEGIN
	INSERT INTO FRIEND_LIST ( strUserID, strFriend1 ) VALUES ( @strUserID, @strFriend )
	IF @@error <> 0
		SET @nRet = 1	-- fail
	ELSE
		SET @nRet = 0	-- success
	RETURN
END

ELSE
BEGIN
	IF @strFriend1 is NULL
		UPDATE FRIEND_LIST SET strFriend1= @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend2 is NULL
		UPDATE FRIEND_LIST SET strFriend2 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend3 is NULL
		UPDATE FRIEND_LIST SET strFriend3 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend4 is NULL
		UPDATE FRIEND_LIST SET strFriend4 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend5 is NULL
		UPDATE FRIEND_LIST SET strFriend5 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend6 is NULL
		UPDATE FRIEND_LIST SET strFriend6 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend7 is NULL
		UPDATE FRIEND_LIST SET strFriend7 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend8 is NULL
		UPDATE FRIEND_LIST SET strFriend8 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend9 is NULL
		UPDATE FRIEND_LIST SET strFriend9 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend10 is NULL
		UPDATE FRIEND_LIST SET strFriend10 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend11 is NULL
		UPDATE FRIEND_LIST SET strFriend11 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend12 is NULL
		UPDATE FRIEND_LIST SET strFriend12 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend13 is NULL
		UPDATE FRIEND_LIST SET strFriend13 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend14 is NULL
		UPDATE FRIEND_LIST SET strFriend14 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend15 is NULL
		UPDATE FRIEND_LIST SET strFriend15 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend16 is NULL
		UPDATE FRIEND_LIST SET strFriend16 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend17 is NULL
		UPDATE FRIEND_LIST SET strFriend17 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend18 is NULL
		UPDATE FRIEND_LIST SET strFriend18 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend19 is NULL
		UPDATE FRIEND_LIST SET strFriend19 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend20 is NULL
		UPDATE FRIEND_LIST SET strFriend20 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend21 is NULL
		UPDATE FRIEND_LIST SET strFriend21 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend22 is NULL
		UPDATE FRIEND_LIST SET strFriend22 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend23 is NULL
		UPDATE FRIEND_LIST SET strFriend23 = @strFriend WHERE strUserID = @strUserID
	ELSE IF @strFriend24 is NULL
		UPDATE FRIEND_LIST SET strFriend24 = @strFriend WHERE strUserID = @strUserID
	ELSE
	BEGIN
		SET @nRet = 2	-- friend list full
		RETURN
	END
	
	IF @@error <> 0
		SET @nRet = 1
	ELSE
		SET @nRet = 0

END
GO

-- ==== 8_CreateStoredProc_INSERT_HACKTOOL_USER.sql ====
/****** Object:  Stored Procedure dbo.INSERT_HACKTOOL_USER    Script Date: 6/6/2006 6:03:33 PM ******/

-- scripted by sungyong 2003.11.18

CREATE PROCEDURE [dbo].[INSERT_HACKTOOL_USER]
@AccountID 	varchar(21), 
@CharID		varchar(21),
@HackToolName 	varchar(512)

AS

INSERT INTO HACKTOOL_USERLOG ( strAccountID, strCharID, strHackToolName ) 
VALUES	                         (@AccountID, @CharID, @HackToolName )
GO

-- ==== 8_CreateStoredProc_INSERT_PROGRAM_CHECK_USER.sql ====
CREATE PROCEDURE [INSERT_PROGRAM_CHECK_USER]
	@strAccountID varchar(21),
	@strCharID    varchar(21),
	@HackToolName varchar(1024)
AS
BEGIN
	INSERT INTO PROGRAMLIST_LOG (strAccountID, strCharID, strHackToolName) VALUES(@strAccountID, @strCharID, @HackToolName)
END
GO

-- ==== 8_CreateStoredProc_KING_CANDIDACY_NOTICE_BOARD_PROC.sql ====
/****** Object:  Stored Procedure dbo.KING_CANDIDACY_NOTICE_BOARD_PROC    Script Date: 6/6/2006 6:03:33 PM ******/


-- created by sungyong 2004.07.09

CREATE PROC [dbo].[KING_CANDIDACY_NOTICE_BOARD_PROC]
@strUserID varchar(21),
@sNoticeLen smallint, 
@byNation tinyint, 
@strNotice varbinary(1024)

AS

declare @nRet smallint
SELECT @nRet = count(strUserID) FROM KING_CANDIDACY_NOTICE_BOARD WHERE  strUserID = @strUserID
IF @nRet > 0
	BEGIN
		UPDATE KING_CANDIDACY_NOTICE_BOARD
		SET sNoticeLen = @sNoticeLen,
		strNotice = @strNotice
		WHERE strUserID = @strUserID
	END
ELSE
	BEGIN
		INSERT INTO KING_CANDIDACY_NOTICE_BOARD (strUserID, byNation, sNoticeLen, strNotice )
		VALUES ( @strUserID, @byNation, @sNoticeLen, @strNotice )
	
	END
GO

-- ==== 8_CreateStoredProc_KING_CANDIDACY_RECOMMEND.sql ====
/****** Object:  Stored Procedure dbo.KING_CANDIDACY_RECOMMEND    Script Date: 6/6/2006 6:03:33 PM ******/


-- 2004.07.07. sungyong

CREATE PROCEDURE [dbo].[KING_CANDIDACY_RECOMMEND]
@CharID_1	varchar(21),		--     추천한 사람의 아이디
@CharID_2	varchar(21),		--     추천받은 사람의 아이디
@nNation	tinyint,			--     소속국가
@nRet		smallint OUTPUT

AS

declare @nNationValue tinyint
declare @nKnights	smallint

SELECT * FROM KING_ELECTION_LIST WHERE  strName = @CharID_2 and byType = 4
IF @@ROWCOUNT <> 0		-- 추천되어 있는 경우
BEGIN
	SET @nRet = -5
	RETURN
END

SELECT @nNationValue = Nation, @nKnights = Knights FROM USERDATA WHERE  strUserId = @CharID_2
IF @@ROWCOUNT = 0		-- 해당 유저가 없는 경우
BEGIN
	SET @nRet = -1
	RETURN
END

IF @nNationValue <> @nNation	-- 추천인과 추천자의 국가가 다른경우
BEGIN
	SET @nRet = -4
	RETURN
END

-- 추천인 리스트에서 삭제
DELETE FROM KING_ELECTION_LIST WHERE strName = @CharID_1 and byType = 3
IF @@ROWCOUNT = 0		-- 추천권한이 없는 경우
begin 
	SET @nRet = -3
	return
end

INSERT INTO KING_ELECTION_LIST (byType, byNation, nKnights, strName, nMoney )
	VALUES ( 4, @nNation, @nKnights, @CharID_2, 0 )

SET @nRet =  @nKnights
GO

-- ==== 8_CreateStoredProc_KING_CHANGE_TAX.sql ====
/****** Object:  Stored Procedure dbo.KING_CHANGE_TAX    Script Date: 6/6/2006 6:03:33 PM ******/

-- created by sungyong 2004.07.09

CREATE PROC [KING_CHANGE_TAX]
@byType tinyint,
@byNation tinyint,
@nKarusTax1	int, 
@nKarusTax2	int,
@nKarusTax3	int,
@nElmoTax1	int,
@nElmoTax2     int,
@nElmoTax3     int

AS

IF @byType = 4	-- 세율변경
	BEGIN
		UPDATE KING_SYSTEM
		SET byTerritoryTariff = @nKarusTax1
		WHERE byNation = @byNation
	END
ELSE IF @byType = 2	-- 세금징수
	BEGIN
		UPDATE KING_SYSTEM
		SET nTerritoryTax = @nKarusTax1
		WHERE byNation = @byNation
	END
ELSE IF @byType = 5	-- 조공징수
	BEGIN
		UPDATE KING_SYSTEM
		SET nTribute = @nKarusTax1
		WHERE byNation = @byNation
	END
ELSE IF @byType = 6	-- 
	BEGIN
		-- 카루스 세금 걷어들이기
		UPDATE KING_SYSTEM
		SET nTerritoryTax = @nKarusTax1, nTribute = @nKarusTax2, nNationalTreasury = @nKarusTax3
		WHERE byNation = 1

		-- 엘모 세금 걷어들이기
		UPDATE KING_SYSTEM
		SET nTerritoryTax = @nElmoTax1, nTribute = @nElmoTax2, nNationalTreasury = @nElmoTax3
		WHERE byNation = 2
	END
GO

-- ==== 8_CreateStoredProc_KING_ELECTION_PROC.sql ====
/****** Object:  Stored Procedure dbo.KING_ELECTION_PROC    Script Date: 6/6/2006 6:03:33 PM ******/

-- 2004.07.07. sungyong

CREATE PROCEDURE [KING_ELECTION_PROC]
@strAccountID	varchar(21),		--     투표한 사람의 계정
@strCharID	varchar(21),		--     투표한 사람의 아이디
@byNation	tinyint,
@strCandidacyID	varchar(21),		--     뽑은 사람 아이디
@nRet		smallint OUTPUT

AS

declare @nRow smallint

SELECT @nRow = count(strAccountID) FROM KING_BALLOT_BOX WHERE  strAccountID = @strAccountID
IF @nRow > 0		-- 투표를 한 사람
BEGIN
	SET @nRet = -3
	RETURN
END

INSERT INTO KING_BALLOT_BOX (strAccountID, strCharID, byNation, strCandidacyID )
	VALUES ( @strAccountID, @strCharID, @byNation, @strCandidacyID )

UPDATE KING_ELECTION_LIST SET nMoney = nMoney+1 
WHERE  byType = 4 and strName = @strCandidacyID

SET @nRet =  1
RETURN
GO

-- ==== 8_CreateStoredProc_KING_IMPEACHMENT_ELECTION.sql ====
/****** Object:  Stored Procedure dbo.KING_IMPEACHMENT_ELECTION    Script Date: 6/6/2006 6:03:33 PM ******/

-- 2004.07.07. sungyong

CREATE PROCEDURE [dbo].[KING_IMPEACHMENT_ELECTION]
@byResult	tinyint,
@byNation	tinyint,
@strAccountID	varchar(21),		--     투표한 사람의 계정
@strCharID	varchar(21),		--     투표한 사람의 아이디
@nRet		smallint OUTPUT

AS

declare @nRow smallint

SELECT @nRow = count(strAccountID) FROM KING_BALLOT_BOX WHERE  strAccountID = @strAccountID
IF @nRow > 0		-- 투표를 한 사람
BEGIN
	SET @nRet = -3
	RETURN
END

IF @byResult = 1
BEGIN
	INSERT INTO KING_BALLOT_BOX (strAccountID, strCharID, byNation, strCandidacyID )
		VALUES ( @strAccountID, @strCharID, @byNation, 'Y' )
END
ELSE IF @byResult = 2
BEGIN
	INSERT INTO KING_BALLOT_BOX (strAccountID, strCharID, byNation, strCandidacyID )
		VALUES ( @strAccountID, @strCharID, @byNation, 'N' )
END

SET @nRet =  1
RETURN
GO

-- ==== 8_CreateStoredProc_KING_IMPEACHMENT_REQUEST_ELECTION.sql ====
/****** Object:  Stored Procedure dbo.KING_IMPEACHMENT_REQUEST_ELECTION    Script Date: 6/6/2006 6:03:33 PM ******/

-- created by sungyong 2004.07.13

CREATE PROC [dbo].[KING_IMPEACHMENT_REQUEST_ELECTION]
@byType smallint,
@byNation tinyint,
@strUserID varchar(21)

AS

UPDATE KING_ELECTION_LIST
SET nKnights = @byType
WHERE strName = @strUserID and byType = 2
GO

-- ==== 8_CreateStoredProc_KING_IMPEACHMENT_RESULT.sql ====
/****** Object:  Stored Procedure dbo.KING_IMPEACHMENT_RESULT    Script Date: 6/6/2006 6:03:33 PM ******/

-- 2004.07.07. sungyong

CREATE PROCEDURE [KING_IMPEACHMENT_RESULT]
@byNation	tinyint,
@nTotalMan	smallint OUTPUT,
@nAgreeMan	smallint OUTPUT

AS

declare @nRow smallint

SELECT @nTotalMan = count(strAccountID) FROM KING_BALLOT_BOX WHERE  byNation = @byNation
SELECT @nAgreeMan = count(strAccountID) FROM KING_BALLOT_BOX WHERE  strCandidacyID = 'Y'
GO

-- ==== 8_CreateStoredProc_KING_INSERT_PRIZE_EVENT.sql ====
/****** Object:  Stored Procedure dbo.KING_INSERT_PRIZE_EVENT    Script Date: 6/6/2006 6:03:33 PM ******/

-- created by sungyong 2004.07.09

CREATE PROCEDURE [dbo].[KING_INSERT_PRIZE_EVENT]
        @byType tinyint,
        @byNation tinyint,
        @nAmount int,
        @strUserID varchar(21)
AS
UPDATE KING_SYSTEM SET nNationalTreasury = nNationalTreasury - @nAmount WHERE byNation = @byNation
GO

-- ==== 8_CreateStoredProc_KING_UPDATE_ELECTION_LIST.sql ====
/****** Object:  Stored Procedure dbo.KING_UPDATE_ELECTION_LIST    Script Date: 6/6/2006 6:03:33 PM ******/

-- created by sungyong 2004.07.09

CREATE PROC [KING_UPDATE_ELECTION_LIST]
@byDBType tinyint,
@byType tinyint,
@byNation tinyint,
@nKnights smallint,
@nAmount int,
@strUserID varchar(21)

AS

IF @byDBType = 1
BEGIN
	INSERT INTO KING_ELECTION_LIST (byType, byNation, nKnights, strName, nMoney )
	VALUES ( @byType, @byNation, @nKnights, @strUserID, @nAmount )
END
ELSE IF @byDBType = 2
BEGIN
	DELETE FROM KING_ELECTION_LIST
	WHERE byType = @byType and strName = @strUserID
END

IF @byType = 1
begin
	UPDATE KING_SYSTEM SET strKingName = @strUserID WHERE byNation = @byNation
end
GO

-- ==== 8_CreateStoredProc_KING_UPDATE_ELECTION_SCHDULE.sql ====
/****** Object:  Stored Procedure dbo.KING_UPDATE_ELECTION_SCHDULE    Script Date: 6/6/2006 6:03:33 PM ******/

-- 2004.07.07. sungyong

CREATE PROCEDURE [KING_UPDATE_ELECTION_SCHDULE]
@byType	tinyint,
@byNation	tinyint,
@sYear		smallint,
@byMonth	tinyint,
@byDay	tinyint,
@byHour	tinyint,
@byMinute	tinyint

AS

IF @byType = 0
	begin
		UPDATE KING_SYSTEM SET byType=@byType, sYear=@sYear, byMonth=@byMonth, byDay=@byDay, byHour=@byHour, byMinute=@byMinute,
					 byImType = 0, sImYear=0, byImMonth=0, byImDay=0, byImHour=0, byImMinute=0, strKingName=null
		WHERE byNation = @byNation
	end
else
	begin
		UPDATE KING_SYSTEM SET byType=@byType, sYear=@sYear, byMonth=@byMonth, byDay=@byDay, byHour=@byHour, byMinute=@byMinute
		WHERE byNation = @byNation
	end
GO

-- ==== 8_CreateStoredProc_KING_UPDATE_ELECTION_STATUS.sql ====
/****** Object:  Stored Procedure dbo.KING_UPDATE_ELECTION_STATUS    Script Date: 6/6/2006 6:03:33 PM ******/

-- created by sungyong 2004.07.13

CREATE PROC [KING_UPDATE_ELECTION_STATUS]
@byType tinyint,
@byNation tinyint

AS

UPDATE KING_SYSTEM
SET byType = @byType
WHERE byNation = @byNation

IF @byType = 1				-- 추천
BEGIN
	DELETE FROM KING_ELECTION_LIST WHERE byNation = @byNation
	DELETE FROM KING_BALLOT_BOX WHERE byNation = @byNation
	DELETE FROM KING_CANDIDACY_NOTICE_BOARD WHERE byNation = @byNation
END
ELSE IF @byType = 2				-- 추천 마감중이라면 추천리스트 삭제
BEGIN
	DELETE FROM KING_ELECTION_LIST WHERE byType = 3 and byNation = @byNation
END
IF @byType = 7				-- 왕이 뽑혔다면..
BEGIN
	DELETE FROM KING_ELECTION_LIST WHERE byType = 4 and byNation = @byNation
END
IF @byType = 0				-- 왕이 뽑히지 않았다면..
BEGIN
	DELETE FROM KING_ELECTION_LIST WHERE byType = 4 and byNation = @byNation
END
GO

-- ==== 8_CreateStoredProc_KING_UPDATE_IMPEACHMENT_STATUS.sql ====
/****** Object:  Stored Procedure dbo.KING_UPDATE_IMPEACHMENT_STATUS    Script Date: 6/6/2006 6:03:33 PM ******/

-- created by sungyong 2004.07.13

CREATE PROC [dbo].[KING_UPDATE_IMPEACHMENT_STATUS]
@byType tinyint,
@byNation tinyint,
@sYear smallint,
@byMonth tinyint,
@byDay tinyint,
@byHour tinyint,
@byMinute tinyint,
@strUserID varchar(21)

AS



IF @byType = 1				-- 탄핵신청
	BEGIN
		UPDATE KING_SYSTEM
		SET byImType = @byType, sImYear = @sYear, byImMonth = @byMonth, byImDay = @byDay, byImHour = @byHour, byImMinute = @byMinute, strImRequestID = @strUserID
		WHERE byNation = @byNation
	
		UPDATE KING_ELECTION_LIST
		SET nKnights = 0
		WHERE byNation = @byNation
	
		UPDATE KING_ELECTION_LIST
		SET nKnights = 1
		WHERE byNation = @byNation and strName = @strUserID
	
		DELETE FROM KING_BALLOT_BOX WHERE byNation = @byNation
	END
ELSE IF @byType = 0	
	BEGIN
		UPDATE KING_SYSTEM
		SET byImType = @byType, sImYear = 0, byImMonth = 0, byImDay = 0, byImHour = 0, byImMinute = 0, strImRequestID = null
		WHERE byNation = @byNation
	
		UPDATE KING_ELECTION_LIST
		SET nKnights = 0
		WHERE byNation = @byNation

		DELETE FROM KING_BALLOT_BOX WHERE byNation = @byNation
	END
ELSE
	BEGIN
		UPDATE KING_SYSTEM
		SET byImType = @byType
		WHERE byNation = @byNation
	END
GO

-- ==== 8_CreateStoredProc_KING_UPDATE_NOAH_OR_EXP_EVENT.sql ====
/****** Object:  Stored Procedure dbo.KING_UPDATE_NOAH_OR_EXP_EVENT    Script Date: 6/6/2006 6:03:33 PM ******/

-- created by sungyong 2004.07.09

CREATE PROC [KING_UPDATE_NOAH_OR_EXP_EVENT]
@byType tinyint,
@byNation tinyint,
@byAmount tinyint,
@byDay tinyint,
@byHout tinyint,
@byMinute tinyint,
@sDurationTime	smallint

AS

IF @byType = 1			-- 노아보상이벤트
	BEGIN
		UPDATE KING_SYSTEM
		SET byNoahEvent = @byAmount, byNoahEvent_Day = @byDay, byNoahEvent_Hour = @byHout, 
			byNoahEvent_Minute = @byMinute, sNoahEvent_Duration = @sDurationTime
		WHERE byNation = @byNation
	END
ELSE IF @byType = 2		-- 경험치 보상 이벤트
	BEGIN
		UPDATE KING_SYSTEM
		SET byExpEvent = @byAmount, byExpEvent_Day = @byDay, byExpEvent_Hour = @byHout, 
			byExpEvent_Minute = @byMinute, sExpEvent_Duration = @sDurationTime
		WHERE byNation = @byNation
	END
GO

-- ==== 8_CreateStoredProc_KNIGHTS_RATING_UPDATE.sql ====
/****** Object:  Stored Procedure dbo.KNIGHTS_RATING_UPDATE    Script Date: 6/6/2006 6:03:32 PM ******/

-- Created By Sungyong 2002. 10. 14

CREATE PROCEDURE [KNIGHTS_RATING_UPDATE] AS

if exists (select * from sysobjects where id = object_id(N'[dbo].[rating_temp]') and OBJECTPROPERTY(id, N'IsUserTable') = 1)
drop table [dbo].[rating_temp]
CREATE TABLE [dbo].[rating_temp] (
	[nRank] [int] IDENTITY (1, 1) NOT NULL,
	[shIndex] [smallint] NOT NULL,
	[strName] [varchar] (21) NOT NULL,
	[nPoints] [int] NOT NULL,
) ON [PRIMARY]


INSERT INTO rating_temp SELECT IDNum, IDName, Points FROM KNIGHTS ORDER BY Points DESC

CREATE  INDEX [IX_rating_rank] ON [dbo].[rating_temp]([nRank]) ON [PRIMARY]
CREATE  INDEX [IX_rating_name] ON [dbo].[rating_temp]([strName]) ON [PRIMARY]

if exists (select * from sysobjects where id = object_id(N'[dbo].[KNIGHTS_RATING]') and OBJECTPROPERTY(id, N'IsUserTable') = 1)
drop table [dbo].[KNIGHTS_RATING]
EXEC sp_rename 'rating_temp','KNIGHTS_RATING'
GO

-- ==== 8_CreateStoredProc_LOAD_ACCOUNT_CHARID.sql ====
/****** Object:  Stored Procedure dbo.LOAD_ACCOUNT_CHARID    Script Date: 6/6/2006 6:03:33 PM ******/



-- Scripted by Samma
-- 2002.01.18

CREATE PROCEDURE [LOAD_ACCOUNT_CHARID]
@Accountid 	varchar(21)
AS

SELECT strCharID1, strCharID2, strCharID3, NULL, NULL FROM ACCOUNT_CHAR WHERE strAccountID = @Accountid

RETURN @@ROWCOUNT
GO

-- ==== 8_CreateStoredProc_LOAD_CHAR_INFO.sql ====
/****** Object:  Stored Procedure dbo.LOAD_CHAR_INFO    Script Date: 6/6/2006 6:03:32 PM ******/

-- Scripted by Samma
-- 2002.01.18
-- modifed by Sungyong 2002.10.29 ,, add zone filed

CREATE PROCEDURE [LOAD_CHAR_INFO]
@CharId	varchar(21),
@nRet		smallint OUTPUT
AS

SELECT @nRet = COUNT(strUserId) FROM USERDATA WHERE strUserId = @CharId
IF @nRet = 0
	RETURN

SELECT Race, Class, HairColor, [Level], Face, Zone, strItem FROM USERDATA WHERE strUserID = @CharId

SET @nRet = 1
RETURN
GO

-- ==== 8_CreateStoredProc_LOAD_KNIGHTS_MEMBERS.sql ====
/****** Object:  Stored Procedure dbo.LOAD_KNIGHTS_MEMBERS    Script Date: 6/6/2006 6:03:32 PM ******/

-- Scripted by Sungyong
-- 2002.09.26

CREATE PROCEDURE [LOAD_KNIGHTS_MEMBERS]
@knightsindex	smallint
AS

SELECT strUserId, Fame, [Level], Class FROM USERDATA WHERE Knights = @knightsindex

--SET @nRet = 1
--RETURN
GO

-- ==== 8_CreateStoredProc_LOAD_PREMIUM_SERVICE_USER.sql ====
CREATE PROCEDURE [LOAD_PREMIUM_SERVICE_USER] 
        @AccountID varchar(21),
        @type int output, 
        @days int output 
AS 
BEGIN 
        DECLARE @PremiumExpire datetime

        SELECT @PremiumExpire = PremiumExpire FROM TB_USER WHERE strAccountID = @AccountID
        SET @days = DateDiff(dd, GetDate(), @PremiumExpire)
        SET @type = 1
        IF @days <= 0 OR @@ERROR <> 0 OR @days IS NULL
        BEGIN
                SET @type = 0
                SET @days = 0
        END
END
GO

-- ==== 8_CreateStoredProc_LOAD_RENTAL_DATA.sql ====
/****** Object:  Stored Procedure dbo.LOAD_RENTAL_DATA    Script Date: 6/6/2006 6:03:33 PM ******/



-- Created 2004.03.22 by sungyong

CREATE PROCEDURE [dbo].[LOAD_RENTAL_DATA]
@strAccountID	varchar(21)
AS

declare @current_time smalldatetime
SET @current_time = getdate()

SELECT strUserID, byRentalType, byRegType, nRentalIndex, nItemIndex, sDurability, nSerialNumber, nRentalMoney, sRentalTime, sDuringTime=datediff( n, timeRental, @current_time ), timeRental
FROM USER_RENTAL_ITEM
WHERE strAccountID = @strAccountID

-- sRentalTime와 sDuringTime타임을 비교하여 기간이 다 된거면 삭제처리.....
DELETE FROM USER_RENTAL_ITEM 
WHERE strAccountID = @strAccountID and (byRentalType=2 or byRentalType=3) and sRentalTime< datediff( n, timeRental, @current_time ) 

-- 대여중이면서 대여료를 받지 않은 것을 0으로 바꾸어줌...
UPDATE USER_RENTAL_ITEM
SET nRentalMoney = 0
WHERE strAccountID = @strAccountID and byRentalType=2 and nRentalMoney>0
GO

-- ==== 8_CreateStoredProc_LOAD_SAVED_MAGIC.sql ====
/****** Object:  Stored Procedure dbo.LOAD_SAVED_MAGIC    Script Date: 6/6/2006 6:03:33 PM ******/


CREATE PROCEDURE [LOAD_SAVED_MAGIC]
@CharId	varchar(21),
@nRet		smallint OUTPUT
AS

SELECT @nRet = COUNT(strCharId) FROM USER_SAVED_MAGIC WHERE strCharId = @CharId
IF @nRet = 0
	RETURN

SELECT nSkill1, nDuring1, nSkill2, nDuring2,nSkill3, nDuring3,nSkill4, nDuring4,nSkill5, nDuring5,nSkill6, nDuring6,nSkill7, nDuring7,nSkill8, nDuring8,nSkill9, nDuring9,nSkill10, nDuring10 FROM USER_SAVED_MAGIC WHERE strCharID = @CharId

SET @nRet = 1
RETURN
GO

-- ==== 8_CreateStoredProc_LOAD_USER_DATA.sql ====
/****** Object:  Stored Procedure dbo.LOAD_USER_DATA    Script Date: 6/6/2006 6:03:33 PM ******/

/****** 개체: 저장 프로시저 dbo.LOAD_USER_DATA    스크립트 날짜: 2002-11-14 오전 11:18:04 ******/
-- modifed by Sungyong 2003.04.09
-- 2004.04.22 월간기여도(LoyaltyMonthly) 추가 arycoat

CREATE PROCEDURE [LOAD_USER_DATA]
@AccountID	varchar(21),
@id			varchar(21),
@nRet		smallint OUTPUT
AS
DECLARE @charid1 varchar(21), @charid2 varchar(21), @charid3 varchar(21)
BEGIN
	SET @nRet = 0
	SELECT @charid1 = ISNULL(strCharID1, ''), @charid2 = ISNULL(strCharID2, ''), @charid3 = ISNULL(strCharID3, '') FROM ACCOUNT_CHAR WHERE strAccountID = @AccountID
	IF @id NOT IN(@charid1, @charid2, @charid3)
        RETURN

	SELECT Nation, Race, Class, HairColor, Rank, Title, [Level], [Exp], Loyalty, Face, City, Knights, Fame, 
	 Hp, Mp, Sp, Strong, Sta, Dex, Intel, Cha, Authority, Points, Gold, [Zone], Bind, PX, PZ, PY, dwTime, strSkill, strItem,strSerial, sQuestCount, strQuest, MannerPoint, LoyaltyMonthly
	FROM	USERDATA WHERE strUserId = @id

	SET @nRet = @@RowCount
END
GO

-- ==== 8_CreateStoredProc_LOAD_WEB_ITEMMALL.sql ====
/****** Object:  Stored Procedure dbo.LOAD_WEB_ITEMMALL    Script Date: 6/6/2006 6:03:32 PM ******/



-- Created 2003.06.27 by Samma

CREATE PROCEDURE [LOAD_WEB_ITEMMALL]
@strCharID	varchar(21)
AS

SELECT strAccountID, ItemID, ItemCount, BuyTime FROM WEB_ITEMMALL WHERE strCharID = @strCharID

DELETE FROM WEB_ITEMMALL WHERE strCharID = @strCharID
GO

-- ==== 8_CreateStoredProc_NATION_SELECT.sql ====
/****** Object:  Stored Procedure dbo.NATION_SELECT    Script Date: 6/6/2006 6:03:33 PM ******/



-- Created by Samma
-- 2002.01.18

CREATE PROCEDURE [NATION_SELECT]
@nRet		smallint	OUTPUT,
@AccountID 	varchar(21),
@Nation	tinyint
AS

DECLARE @Row tinyint
	SET @Row = 0

--	SELECT @Row = COUNT(*) FROM  ACCOUNT_CHAR  WHERE strAccountID = @AccountID
--	IF @Row > 0	
--	BEGIN
--		SET @nRet = -1
--		RETURN
--	END

BEGIN TRAN	

	SELECT @Row = COUNT(*) FROM  ACCOUNT_CHAR  WHERE strAccountID = @AccountID
	IF @Row > 0
		UPDATE ACCOUNT_CHAR SET bNation = @Nation WHERE strAccountID = @AccountID
	ELSE
		INSERT INTO ACCOUNT_CHAR (strAccountID, bNation ) VALUES (@AccountID, @Nation)

	SELECT @Row = COUNT(*) FROM  WAREHOUSE  WHERE strAccountID = @AccountID
	IF @Row = 0	
		INSERT INTO WAREHOUSE ( strAccountID ) VALUES (@AccountID)

	IF @@ERROR <> 0
	BEGIN	 
		ROLLBACK TRAN 
		SET @nRet =  -2	
		RETURN
	END
	
COMMIT TRAN
SET @nRet =  1
GO

-- ==== 8_CreateStoredProc_PROC_INSERT_CURRENTUSER.sql ====
CREATE PROCEDURE [PROC_INSERT_CURRENTUSER]
	@AccountID varchar(21),
	@CharID varchar(21),
	@nServerNo smallint,
	@strServerIP varchar(15),
	@ClientIP varchar(15),
	@nRet smallint output
AS
INSERT INTO CURRENTUSER (strAccountID, strCharID, nServerNo, strServerIP, strClientIP ) Values (@AccountID, @CharID, @nServerNo, @strServerIP, @ClientIP )
SET @nRet = 1
GO

-- ==== 8_CreateStoredProc_RANK_KNIGHTS.sql ====
CREATE PROCEDURE [RANK_KNIGHTS]
AS

UPDATE KNIGHTS SET Points=0

SET NOCOUNT ON
DECLARE @KnightsIndex smallint
DECLARE @SumLoyalty int

DECLARE job1 CURSOR FOR
    SELECT
        IDNum
    FROM KNIGHTS

OPEN job1
FETCH NEXT FROM job1
INTO @KnightsIndex
WHILE @@fetch_status = 0 
BEGIN

	SET @SumLoyalty = 0
	SELECT
	    @SumLoyalty=Sum(Loyalty)
	FROM USERDATA
	WHERE
	    Knights = @KnightsIndex And
	    City <> 255 AND
	    Authority NOT IN (0, 250, 255)

	IF @SumLoyalty <> 0
		UPDATE KNIGHTS SET Points = @SumLoyalty WHERE IDNum = @KnightsIndex

	FETCH NEXT FROM job1
	INTO @KnightsIndex
END
CLOSE job1
DEALLOCATE job1
SET NOCOUNT OFF

-- ranking 
UPDATE KNIGHTS SET Ranking=0 WHERE Ranking>0

-- ranking procedure call
EXEC KNIGHTS_RATING_UPDATE 

DECLARE @Knights_1 smallint
DECLARE @Knights_2 smallint
DECLARE @Knights_3 smallint
DECLARE @Knights_4 smallint
DECLARE @Knights_5 smallint

SELECT @Knights_1 = shIndex FROM KNIGHTS_RATING WHERE nRank=1
SELECT @Knights_2 = shIndex FROM KNIGHTS_RATING WHERE nRank=2
SELECT @Knights_3 = shIndex FROM KNIGHTS_RATING WHERE nRank=3
SELECT @Knights_4 = shIndex FROM KNIGHTS_RATING WHERE nRank=4
SELECT @Knights_5 = shIndex FROM KNIGHTS_RATING WHERE nRank=5

UPDATE KNIGHTS SET Ranking=1 WHERE IDNum=@Knights_1
UPDATE KNIGHTS SET Ranking=2 WHERE IDNum=@Knights_2
UPDATE KNIGHTS SET Ranking=3 WHERE IDNum=@Knights_3
UPDATE KNIGHTS SET Ranking=4 WHERE IDNum=@Knights_4
UPDATE KNIGHTS SET Ranking=5 WHERE IDNum=@Knights_5
GO

-- ==== 8_CreateStoredProc_RENTAL_ITEM_CANCEL.sql ====
/****** Object:  Stored Procedure dbo.RENTAL_ITEM_CANCEL    Script Date: 6/6/2006 6:03:33 PM ******/


-- 2004.03.26. sungyong

CREATE PROCEDURE [RENTAL_ITEM_CANCEL]
@AccountID	varchar(21),		--     등록자 계정
@CharID	varchar(21),			--     등록자 캐릭 아이디
@nRentalIndex  int,
@nItemNumber   int,
@nRet		smallint OUTPUT

AS

--SET @Row = 0

-- rentallist 삭제
DELETE FROM RENTAL_ITEM WHERE nRentalIndex = @nRentalIndex and nItemIndex = @nItemNumber

-- 임대자정보에 대여정보 삭제
DELETE FROM USER_RENTAL_ITEM WHERE nRentalIndex = @nRentalIndex and nItemIndex = @nItemNumber

SET @nRet =  1
GO

-- ==== 8_CreateStoredProc_RENTAL_ITEM_DESTORY.sql ====
/****** Object:  Stored Procedure dbo.RENTAL_ITEM_DESTORY    Script Date: 6/6/2006 6:03:33 PM ******/


-- 2004.03.26. sungyong

CREATE PROCEDURE [RENTAL_ITEM_DESTORY]
@AccountID	varchar(21),
@CharID	varchar(21),
@nItemNumber   int,
@nRentalIndex   int,
@nDurability	smallint,
@nRet		smallint OUTPUT

AS

DELETE FROM USER_RENTAL_ITEM WHERE strAccountID = @AccountID and nItemIndex = @nItemNumber

EXEC RENTAL_ITEM_DURABILITY_UPDATE @nRentalIndex, @nDurability

SET @nRet =  1
GO

-- ==== 8_CreateStoredProc_RENTAL_ITEM_DURABILITY_UPDATE.sql ====
/****** Object:  Stored Procedure dbo.RENTAL_ITEM_DURABILITY_UPDATE    Script Date: 6/6/2006 6:03:34 PM ******/



-- 2004.04.22. sungyong
CREATE PROCEDURE [RENTAL_ITEM_DURABILITY_UPDATE]
@nRentalIndex  int,
@nDurability   int

AS

DECLARE @Row tinyint
DECLARE @LendercharID varchar(21), @LenderAccountID varchar(21)

SET @Row = 0

SELECT @LendercharID = strLenderCharID, @LenderAccountID = strLenderAcID
FROM RENTAL_ITEM_LIST 
WHERE nRentalIndex = @nRentalIndex

-- 임대자정보에 내구력 업데이트
UPDATE USER_RENTAL_ITEM
SET sDurability = @nDurability
WHERE strAccountID = @LenderAccountID and nRentalIndex = @nRentalIndex
GO

-- ==== 8_CreateStoredProc_RENTAL_ITEM_LEND.sql ====
/****** Object:  Stored Procedure dbo.RENTAL_ITEM_LEND    Script Date: 6/6/2006 6:03:34 PM ******/


-- 2004.03.26. sungyong
CREATE PROCEDURE [RENTAL_ITEM_LEND]
@AccountID	varchar(21),		--     대여자 계정
@CharID	varchar(21),		--     대여자 캐릭 아이디
@nRentalIndex  int,
@nItemNumber   int,
@nRet		smallint OUTPUT

AS
SET @nRet =  -5
RETURN

DECLARE @Row tinyint, @sDurability smallint, @nSerialNumber bigint
DECLARE @bItemType tinyint, @bItemClass tinyint, @sRentalTime smallint, @nMoney int, @LendercharID varchar(21), @LenderAccountID varchar(21)
DECLARE @timeLend smalldatetime, @timeRegister smalldatetime
SET @Row = 0
SET @timeLend = getdate()

SELECT @sDurability=sDurability, @nSerialNumber=nSerialNumber, @bItemType=byItemType, @bItemClass=byClass, 
       @sRentalTime=sRentalTime, @nMoney=nRentalMoney, @LendercharID=strLenderCharID, @LenderAccountID=strLenderAcID, @timeRegister=timeRegister
FROM RENTAL_ITEM 
WHERE nRentalIndex = @nRentalIndex and nItemIndex = @nItemNumber

IF @bItemType = 0
BEGIN
	SET @nRet =  -5
	RETURN
END

-- list에 입력
INSERT INTO 
RENTAL_ITEM_LIST ( nRentalIndex, nItemIndex, sDurability, nSerialNumber, byItemType, byClass, sRentalTime, nRentalMoney, strLenderCharID, strLenderAcID, strBorrowerCharID, strBorrowerAcID, timeLender, timeRegister ) 
VALUES	 (@nRentalIndex, @nItemNumber, @sDurability, @nSerialNumber, @bItemType, @bItemClass, @sRentalTime, @nMoney, @LendercharID, @LenderAccountID, @CharID, @AccountID, @timeLend, @timeLend )

-- rentallist 삭제
DELETE FROM RENTAL_ITEM WHERE nRentalIndex = @nRentalIndex and nItemIndex = @nItemNumber

-- 대여자정보에 추가
INSERT INTO 
USER_RENTAL_ITEM ( strUserID, strAccountID, byRentalType, nRentalIndex, nItemIndex, sDurability, nSerialNumber, nRentalMoney, sRentalTime, sDuringTime, timeRental, timeRegister ) 
VALUES	         ( @CharID,   @AccountID,   3,           @nRentalIndex, @nItemNumber, @sDurability, @nSerialNumber, 0, 	      @sRentalTime, @sRentalTime, @timeLend, @timeRegister )

-- 임대자정보에 대여정보 추가
UPDATE USER_RENTAL_ITEM
SET byRentalType=2, nRentalMoney = @nMoney, timeRental = @timeLend
WHERE strAccountID = @LenderAccountID and nRentalIndex = @nRentalIndex

SET @nRet =  1
GO

-- ==== 8_CreateStoredProc_RENTAL_ITEM_REGISTER.sql ====
/****** Object:  Stored Procedure dbo.RENTAL_ITEM_REGISTER    Script Date: 6/6/2006 6:03:34 PM ******/


CREATE PROCEDURE [RENTAL_ITEM_REGISTER]
@charID		varchar(21),
@AccountID	varchar(21),
@sRentalTime	smallint,
@nItemID	int,
@sDurability	smallint,
@nMoney		int,
@bGameBangType	tinyint,
@bItemType	tinyint,
@bItemClass	tinyint,
@nSerialNumber 	bigint,
@nRet_Index   	int OUTPUT,
@nRet		smallint OUTPUT

AS

DECLARE @Row tinyint, @nRentalIndex int
DECLARE @timeRegister smalldatetime
SET @Row = 0
SET @nRet_Index  = -1
SET @timeRegister = getdate()

---------------------------------------
SET @nRet =  -9
RETURN


SELECT @Row = COUNT(*) FROM RENTAL_ITEM WHERE nItemIndex = @nItemID and strLenderAcID = @AccountID 
IF @Row > 0
BEGIN
	SET @nRet =  -9
	RETURN
END

BEGIN TRAN	

	INSERT INTO 
	RENTAL_ITEM ( nItemIndex, sDurability, nSerialNumber, byRegType, byItemType, byClass, sRentalTime, nRentalMoney, strLenderCharID, strLenderAcID ) 
	VALUES	 (@nItemID, @sDurability, @nSerialNumber, @bGameBangType, @bItemType, @bItemClass, @sRentalTime, @nMoney, @charID, @AccountID )
	
	IF @@ERROR <> 0
	BEGIN	 
		ROLLBACK TRAN 
		SET @nRet =  -16
		RETURN
	END

	SELECT @nRentalIndex = nRentalIndex FROM RENTAL_ITEM WHERE nItemIndex = @nItemID and strLenderAcID = @AccountID 

-- 	임대자정보에 추가(등록)
	INSERT INTO 
	USER_RENTAL_ITEM ( strUserID, strAccountID, byRentalType, byRegType, nRentalIndex, nItemIndex, sDurability, nSerialNumber, nRentalMoney, sRentalTime, sDuringTime, timeRegister ) 
	VALUES	         ( @charID,   @AccountID,   1,           @bGameBangType, @nRentalIndex, @nItemID, @sDurability, @nSerialNumber, @nMoney,  @sRentalTime, @sRentalTime, @timeRegister )

	IF @@ERROR <> 0
	BEGIN	 
		ROLLBACK TRAN 
		SET @nRet =  -17
		RETURN
	END

--	SELECT @nRentalIndex = nRentalIndex FROM RENTAL_ITEM WHERE nItemIndex = @nItemID and strLenderAcID = @AccountID 
	SET @nRet_Index  = @nRentalIndex

COMMIT TRAN
SET @nRet =  1
GO

-- ==== 8_CreateStoredProc_RESET_LOYALTY_MONTHLY.sql ====
/****** Object:  Stored Procedure dbo.RESET_LOYALTY_MONTHLY    Script Date: 6/6/2006 6:03:32 PM ******/



--
-- 월간 기여도 초기화
-- 2004. 4. 22 : Arycoat
-- 입력값 : 없음
-- 출력값 : 없음
--

CREATE PROC [RESET_LOYALTY_MONTHLY] AS

UPDATE USERDATA
	SET LoyaltyMonthly = 0
	WHERE LoyaltyMonthly != 0
GO

-- ==== 8_CreateStoredProc_SKILLSHORTCUT_LOAD.sql ====
/****** Object:  Stored Procedure dbo.SKILLSHORTCUT_LOAD    Script Date: 6/6/2006 6:03:32 PM ******/



CREATE proc [SKILLSHORTCUT_LOAD]

@strCharID varchar(21)

as

select nCount, strSkillData from dbo.USERDATA_SKILLSHORTCUT where strCharID = @strCharID
GO

-- ==== 8_CreateStoredProc_SKILLSHORTCUT_SAVE.sql ====
/****** Object:  Stored Procedure dbo.SKILLSHORTCUT_SAVE    Script Date: 6/6/2006 6:03:32 PM ******/



CREATE PROC [SKILLSHORTCUT_SAVE]

@strCharID 	varchar(21),
@nCount	smallint,
@strSkillData	varchar(260)

as

select strCharID from USERDATA_SKILLSHORTCUT where strCharID = @strCharID
if(@@rowcount = 0)
begin
	insert USERDATA_SKILLSHORTCUT values(@strCharID, 0, '')
end

UPDATE USERDATA_SKILLSHORTCUT
Set nCount = @nCount, strSkillData = @strSkillData
where strCharID = @strCharID
GO

-- ==== 8_CreateStoredProc_UPDATE_BATTLE_HERO.sql ====
/****** Object:  Stored Procedure dbo.UPDATE_BATTLE_HERO    Script Date: 6/6/2006 6:03:34 PM ******/

-- sungyong 2003.1.21 create

CREATE PROCEDURE [UPDATE_BATTLE_HERO]
@strCharID		varchar(21),
@strNation		varchar(20),
@strClass		varchar(30),
@strAchievement		varchar(50),
@nIndex			smallint

AS

DECLARE @nRet int
SET @nRet = 0

SELECT @nRet = COUNT(strUserID) FROM HERO_USER WHERE shIndex = @nIndex
IF @nRet = 0
	INSERT INTO HERO_USER ( strUserID, strNation, strClass, strAchievement, shIndex )
         	VALUES ( @strCharID, @strNation, @strClass, @strAchievement, @nIndex )
ELSE
	UPDATE HERO_USER SET strUserID = @strCharID, strNation = @strNation, strClass = @strClass, 
		strAchievement = @strAchievement WHERE shIndex = @nIndex
GO

-- ==== 8_CreateStoredProc_UPDATE_BATTLE_RESULT.sql ====
/****** Object:  Stored Procedure dbo.UPDATE_BATTLE_RESULT    Script Date: 6/6/2006 6:03:34 PM ******/

-- sungyong 2003.01.15 create

CREATE PROCEDURE [UPDATE_BATTLE_RESULT]
@UserId 	varchar(21),
@byNation	tinyint,
@index		smallint

AS

DECLARE @nKarusArea tinyint
DECLARE @nElmoArea tinyint

SELECT @nKarusArea=byKarusArea, @nElmoArea=byElmoArea FROM BATTLE WHERE sIndex=1

IF @byNation = 1		-- Karus Victory
BEGIN
	IF @nKarusArea = 1 or @nKarusArea > 12
		UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId WHERE sIndex = 1
	ELSE
	BEGIN
		IF @nKarusArea = 2
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea-1, byElmoArea=@nElmoArea-1, byArea_1=1 WHERE sIndex = 1
		ELSE IF @nKarusArea = 3
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea-1, byElmoArea=@nElmoArea-1, byArea_2=1 WHERE sIndex = 1
		ELSE IF @nKarusArea = 4
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea-1, byElmoArea=@nElmoArea-1, byArea_3=1 WHERE sIndex = 1
		ELSE IF @nKarusArea = 5
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea-1, byElmoArea=@nElmoArea-1, byArea_4=1 WHERE sIndex = 1
		ELSE IF @nKarusArea = 6
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea-1, byElmoArea=@nElmoArea-1, byArea_5=1 WHERE sIndex = 1
		ELSE IF @nKarusArea = 7
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea-1, byElmoArea=@nElmoArea-1, byArea_6=1 WHERE sIndex = 1
		ELSE IF @nKarusArea = 8
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea-1, byElmoArea=@nElmoArea-1, byArea_7=1 WHERE sIndex = 1
		ELSE IF @nKarusArea = 9
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea-2, byElmoArea=@nElmoArea-2, byArea_7=1, byArea_8=1 WHERE sIndex = 1
		ELSE IF @nKarusArea = 10
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea-2, byElmoArea=@nElmoArea-2, byArea_8=1, byArea_9=1 WHERE sIndex = 1
		ELSE IF @nKarusArea = 11
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea-2, byElmoArea=@nElmoArea-2, byArea_9=1, byArea_10=1 WHERE sIndex = 1
		ELSE IF @nKarusArea = 12
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea-2, byElmoArea=@nElmoArea-2, byArea_10=1, byArea_11=1 WHERE sIndex = 1
	END
END
ELSE IF @byNation = 2	-- Elmo Victory
BEGIN
	IF @nElmoArea = 11 or @nElmoArea < 0
		UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId WHERE sIndex = 1
	ELSE
	BEGIN
		IF @nElmoArea = 0
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea+2, byElmoArea=@nElmoArea+2, byArea_1=2, byArea_2=2 WHERE sIndex = 1
		ELSE IF @nElmoArea = 1
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea+2, byElmoArea=@nElmoArea+2, byArea_2=2, byArea_3=2 WHERE sIndex = 1
		ELSE IF @nElmoArea = 2
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea+2, byElmoArea=@nElmoArea+2, byArea_3=2, byArea_4=2 WHERE sIndex = 1
		ELSE IF @nElmoArea = 3
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea+2, byElmoArea=@nElmoArea+2, byArea_4=2, byArea_5=2 WHERE sIndex = 1
		ELSE IF @nElmoArea = 4
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea+1, byElmoArea=@nElmoArea+1, byArea_5=2 WHERE sIndex = 1
		ELSE IF @nElmoArea = 5
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea+1, byElmoArea=@nElmoArea+1, byArea_6=2 WHERE sIndex = 1
		ELSE IF @nElmoArea = 6
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea+1, byElmoArea=@nElmoArea+1, byArea_7=2 WHERE sIndex = 1
		ELSE IF @nElmoArea = 7
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea+1, byElmoArea=@nElmoArea+1, byArea_8=2 WHERE sIndex = 1
		ELSE IF @nElmoArea = 8
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea+1, byElmoArea=@nElmoArea+1, byArea_9=2 WHERE sIndex = 1
		ELSE IF @nElmoArea = 9
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea+1, byElmoArea=@nElmoArea+1, byArea_10=2 WHERE sIndex = 1
		ELSE IF @nElmoArea = 10
			UPDATE BATTLE SET byNation=@byNation, strUserName=@UserId, byKarusArea=@nKarusArea+1, byElmoArea=@nElmoArea+1, byArea_11=2 WHERE sIndex = 1
	END
END
GO

-- ==== 8_CreateStoredProc_UPDATE_EDITOR_ITEM_DATA.sql ====
/****** Object:  Stored Procedure dbo.UPDATE_EDITOR_ITEM_DATA    Script Date: 6/6/2006 6:03:34 PM ******/

-- Created By Sungyong 2004. 06. 17

CREATE  PROCEDURE [UPDATE_EDITOR_ITEM_DATA]
	@charid 		varchar(21),
	@accountid 		varchar(21),
	@opid 			varchar(21),
	@opip 			varchar(21),
	@sPos			smallint,
	@nItemID1		int,
	@nItemID2		int,
	@byType			tinyint,
	@sDBIndex		smallint
	

AS

IF @sDBIndex = 60
	return

INSERT INTO USER_EDITOR_ITEM (strCharID, strAccountID, strOpID, strOpIP, sDBIndex, sPos, byType, nItemID1, nItemID2, UpdateTime )
	VALUES	 (@charid, @accountid, @opid, @opip, @sDBIndex, @sPos, @byType, @nItemID1, @nItemID2, getdate() )
GO

-- ==== 8_CreateStoredProc_UPDATE_KNIGHTS.sql ====
/****** Object:  Stored Procedure dbo.UPDATE_KNIGHTS    Script Date: 6/6/2006 6:03:32 PM ******/


CREATE PROCEDURE [UPDATE_KNIGHTS]

@nRet		smallint OUTPUT, 
@Type		tinyint,
@UserId 	varchar(21),
@KnightsIndex	smallint,
@Domanation	tinyint

AS

DECLARE @Row tinyint 
DECLARE @Members tinyint
DECLARE @UserMembers tinyint
DECLARE @KnightsNumber smallint
DECLARE @ViceChief_1 varchar(21)
DECLARE @ViceChief_2 varchar(21)
DECLARE @ViceChief_3 varchar(21)
	SET @Row = 0
	SET @KnightsNumber = 0

	SELECT @Row = COUNT(*) FROM KNIGHTS WHERE IDNum = @KnightsIndex
	
	IF @Row = 0
	BEGIN
		SET @nRet =  7
		RETURN
	END

	SELECT @Members = Members, @ViceChief_1=ViceChief_1, @ViceChief_2=ViceChief_2, @ViceChief_3=ViceChief_3 FROM KNIGHTS WHERE IDNum = @KnightsIndex
	IF @Type = 18
		BEGIN
			SELECT @UserMembers = COUNT(*) FROM USERDATA WHERE Knights = @KnightsIndex
			IF @Members >= 36 or @UserMembers >= 36
			BEGIN
				SET @nRet =  8
				RETURN
			END
		END
	ELSE 
		BEGIN
			IF @Members > 36
			BEGIN
				SET @nRet =  8
				RETURN
			END
		END

	SELECT @Row = COUNT(*) FROM USERDATA WHERE strUserId = @UserId
	IF @Row = 0 
	BEGIN
		SET @nRet =  2
		RETURN
	END

--SELECT @ViceChief_1=ViceChief_1, @ViceChief_2=ViceChief_2, @ViceChief_3=ViceChief_3  FROM KNIGHTS WHERE IDNum = @KnightsIndex	

BEGIN TRAN	
	IF @Type = 18					-- JOIN
		BEGIN
			UPDATE KNIGHTS SET Members = Members + 1 WHERE IDNum = @KnightsIndex
			INSERT INTO KNIGHTS_USER ( sIDNum, strUserID  ) VALUES	 (@KnightsIndex,  @UserId )
		END
	ELSE IF @Type = 19 or @Type = 20 or @Type = 23	-- WITHDRAW, REMOVE, REJECT
		BEGIN
			IF @Members <= 1
				UPDATE KNIGHTS SET Members = 1 WHERE IDNum = @KnightsIndex
			ELSE 
				UPDATE KNIGHTS SET Members = Members - 1 WHERE IDNum = @KnightsIndex
			DELETE FROM KNIGHTS_USER WHERE strUserID = @UserId
			IF @ViceChief_1 = @UserId
				UPDATE KNIGHTS SET ViceChief_1 = NULL WHERE IDNum = @KnightsIndex	
			IF @ViceChief_2 = @UserId
				UPDATE KNIGHTS SET ViceChief_2 = NULL WHERE IDNum = @KnightsIndex	
			IF @ViceChief_3 = @UserId
				UPDATE KNIGHTS SET ViceChief_3 = NULL WHERE IDNum = @KnightsIndex	
		END
	ELSE IF @Type = 25				-- Change Chief, 부단장중에 한명이 단장으로 승격시에는 부단장 데이타변수에서 부단장 이름을 빼준다
		BEGIN
			UPDATE KNIGHTS SET Chief = @UserId WHERE IDNum = @KnightsIndex
			IF @ViceChief_1 = @UserId
				UPDATE KNIGHTS SET ViceChief_1 = NULL WHERE IDNum = @KnightsIndex	
			IF @ViceChief_2 = @UserId
				UPDATE KNIGHTS SET ViceChief_2 = NULL WHERE IDNum = @KnightsIndex	
			IF @ViceChief_3 = @UserId
				UPDATE KNIGHTS SET ViceChief_3 = NULL WHERE IDNum = @KnightsIndex	
		END
	ELSE IF @Type = 26				-- Change Vice Chief
		BEGIN
			IF @ViceChief_1 IS NOT NULL AND @ViceChief_2 IS NOT NULL AND @ViceChief_3 IS NOT NULL
			BEGIN
				SET @nRet =  8
				COMMIT TRAN
				RETURN
			END

			IF @ViceChief_1 IS NULL
				UPDATE KNIGHTS SET ViceChief_1 = @UserId WHERE IDNum = @KnightsIndex
			ELSE IF @ViceChief_2 IS NULL
				UPDATE KNIGHTS SET ViceChief_2 = @UserId WHERE IDNum = @KnightsIndex
			ELSE IF @ViceChief_3 IS NULL
				UPDATE KNIGHTS SET ViceChief_3 = @UserId WHERE IDNum = @KnightsIndex
		END
--	ELSE IF @Type = 27				-- Change Officer
	--	UPDATE KNIGHTS SET ViceChief_2 = @UserId WHERE IDNum = @KnightsIndex

	IF @@ERROR <> 0
	BEGIN	 
		ROLLBACK TRAN 
		SET @nRet =  2
		RETURN
	END

	IF @Type = 20	-- REMOVE
		UPDATE USERDATA SET Knights = -1, Fame = 0  WHERE strUserId = @UserId
/*
	IF @Type = 18
		BEGIN
			SELECT @KnightsNumber = Knights FROM USERDATA WHERE strUserId = @UserId
			IF @KnightsNumber <> 0
			BEGIN
				ROLLBACK TRAN 
				SET @nRet =  5
				RETURN
			END
			UPDATE USERDATA SET Knights = @KnightsIndex, Fame = 5   WHERE strUserId = @UserId	-- TRAINEE
		END
	ELSE IF @Type = 19 or @Type = 20 or @Type = 23	-- WITHDRAW, REMOVE, REJECT
		UPDATE USERDATA SET Knights = 0, Fame = 0  WHERE strUserId = @UserId
	ELSE IF @Type = 22				-- ADMIT
		UPDATE USERDATA SET Fame = 3  WHERE strUserId = @UserId
	ELSE IF @Type = 24				-- Punish
		UPDATE USERDATA SET Fame = 6   WHERE strUserId = @UserId	
	ELSE IF @Type = 25				-- Change Chief
		UPDATE USERDATA SET Fame = 1  WHERE strUserId = @UserId
	ELSE IF @Type = 26				-- Change Vice Chief
		UPDATE USERDATA SET Fame = 2  WHERE strUserId = @UserId
	ELSE IF @Type = 27				-- Change Officer
		UPDATE USERDATA SET Fame = 4  WHERE strUserId = @UserId


		
	IF @@ERROR <> 0
	BEGIN	 
		ROLLBACK TRAN 
		SET @nRet =  5
		RETURN
	END	*/
	
COMMIT TRAN
SET @nRet =  0
GO

-- ==== 8_CreateStoredProc_UPDATE_KNIGHTS_ALLIANCE.sql ====
/****** Object:  Stored Procedure dbo.UPDATE_KNIGHTS_ALLIANCE    Script Date: 6/6/2006 6:03:32 PM ******/

-- Created By Sungyong 2003.06.18

CREATE PROCEDURE [UPDATE_KNIGHTS_ALLIANCE]
@byType		tinyint,
@shAlliancIndex		smallint,
@shKnightsIndex	smallint,
@byEmptyIndex		tinyint,
@bySiegeFlag		tinyint

AS

DECLARE @SubKnightsIndex smallint
DECLARE @MercenaryClan_1 smallint
DECLARE @MercenaryClan_2 smallint
SET @SubKnightsIndex = 0
SET @MercenaryClan_1 = 0
SET @MercenaryClan_2 = 0

IF @byType = 44		-- create alliance
BEGIN
	INSERT INTO KNIGHTS_ALLIANCE (sMainAllianceKnights) VALUES (@shAlliancIndex)
	UPDATE KNIGHTS SET bySiegeFlag = @bySiegeFlag, sAllianceKnights = @shAlliancIndex WHERE IDNum = @shAlliancIndex
END
ELSE IF @byType = 46		-- insert alliance
BEGIN
	IF @byEmptyIndex = 1	-- sub knights index
	BEGIN
		UPDATE KNIGHTS_ALLIANCE SET sSubAllianceKnights = @shKnightsIndex WHERE sMainAllianceKnights = @shAlliancIndex	
		UPDATE KNIGHTS SET bySiegeFlag = @bySiegeFlag, sAllianceKnights = @shAlliancIndex WHERE IDNum = @shKnightsIndex	
	END
	IF @byEmptyIndex = 2	-- mercenary clan 1 index
	BEGIN
		UPDATE KNIGHTS_ALLIANCE SET sMercenaryClan_1 = @shKnightsIndex WHERE sMainAllianceKnights = @shAlliancIndex	
		UPDATE KNIGHTS SET bySiegeFlag = @bySiegeFlag, sAllianceKnights = @shAlliancIndex WHERE IDNum = @shKnightsIndex	
	END
	IF @byEmptyIndex = 3	-- mercenary clan 2 index
	BEGIN
		UPDATE KNIGHTS_ALLIANCE SET sMercenaryClan_2 = @shKnightsIndex WHERE sMainAllianceKnights = @shAlliancIndex	
		UPDATE KNIGHTS SET bySiegeFlag = @bySiegeFlag, sAllianceKnights = @shAlliancIndex WHERE IDNum = @shKnightsIndex	
	END
END
ELSE IF @byType = 47 or @byType =  48		-- remove alliance, -- punish alliance
BEGIN
	SELECT @SubKnightsIndex=sSubAllianceKnights, @MercenaryClan_1= sMercenaryClan_1,  @MercenaryClan_2= sMercenaryClan_2 FROM KNIGHTS_ALLIANCE WHERE sMainAllianceKnights = @shAlliancIndex
	IF @SubKnightsIndex = @shKnightsIndex	
	BEGIN
		UPDATE KNIGHTS_ALLIANCE SET sSubAllianceKnights = 0 WHERE sMainAllianceKnights = @shAlliancIndex	
	END
	IF @MercenaryClan_1 = @shKnightsIndex	
	BEGIN
		UPDATE KNIGHTS_ALLIANCE SET sMercenaryClan_1 = 0 WHERE sMainAllianceKnights = @shAlliancIndex	
	END
	IF @MercenaryClan_2 = @shKnightsIndex	
	BEGIN
		UPDATE KNIGHTS_ALLIANCE SET sMercenaryClan_2 = 0 WHERE sMainAllianceKnights = @shAlliancIndex	
	END

	UPDATE KNIGHTS SET bySiegeFlag = 0, sAllianceKnights = 0 WHERE IDNum = @shKnightsIndex	
END
ELSE IF @byType = 49		-- destory alliance
BEGIN
	SELECT @SubKnightsIndex=sSubAllianceKnights, @MercenaryClan_1= sMercenaryClan_1,  @MercenaryClan_2= sMercenaryClan_2 FROM KNIGHTS_ALLIANCE WHERE sMainAllianceKnights = @shAlliancIndex

	UPDATE KNIGHTS SET bySiegeFlag = 0, sAllianceKnights = 0 WHERE IDNum = @shAlliancIndex	

	IF @SubKnightsIndex <> 0
	BEGIN
		UPDATE KNIGHTS SET bySiegeFlag = 0, sAllianceKnights = 0 WHERE IDNum = @SubKnightsIndex	
	END
	IF @MercenaryClan_1 <> 0
	BEGIN
		UPDATE KNIGHTS SET bySiegeFlag = 0, sAllianceKnights = 0 WHERE IDNum = @MercenaryClan_1
	END
	IF @MercenaryClan_2 <> 0
	BEGIN
		UPDATE KNIGHTS SET bySiegeFlag = 0, sAllianceKnights = 0 WHERE IDNum = @MercenaryClan_2
	END

	DELETE FROM KNIGHTS_ALLIANCE WHERE sMainAllianceKnights = @shAlliancIndex	
END
GO

-- ==== 8_CreateStoredProc_UPDATE_KNIGHTS_MARK.sql ====
/****** Object:  Stored Procedure dbo.UPDATE_KNIGHTS_MARK    Script Date: 6/6/2006 6:03:32 PM ******/

-----------------------------------------------------------------------------------------------
-- UPDATE_KNIGHTS_MARK 프로시저 
-- 나이트 기사단 마크를 입력 받아서 Knights 테이블에 업데이트 하고 버전을 자동으로 올려주는 프로시저
-- 업데이트에 트랜젝션을 걸고 1을 리턴하면 정상 처리가 되것으로 생각한다.
-- (처음에 SET @nRet = 0가 의미가 있는지는 모르겠다 )
-- UpdateKnightMark.sql	2003.6.9	정영훈
-----------------------------------------------------------------------------------------------


CREATE PROC [UPDATE_KNIGHTS_MARK]
@nRet SMALLINT  OUTPUT,
@IDNum SMALLINT,@MarkLen SMALLINT, @KnightMark varbinary(2400)

AS

SET @nRet = 0

BEGIN TRAN
	
	UPDATE KNIGHTS
	SET Mark = @KnightMark,
	sMarkVersion = sMarkVersion + 1,
	sMarkLen = @MarkLen
	WHERE IDNum = @IDNum

COMMIT TRAN

SET @nRet = 1
RETURN
GO

-- ==== 8_CreateStoredProc_UPDATE_KNIGHTS_WAR.sql ====
/****** Object:  Stored Procedure dbo.UPDATE_KNIGHTS_WAR    Script Date: 6/6/2006 6:03:32 PM ******/

-- Created By Sungyong 2003.02.06

CREATE PROCEDURE [UPDATE_KNIGHTS_WAR]
@byType		tinyint,
@shWhite		smallint,
@shBlue		smallint

AS

DECLARE @strWhiteName varchar(21)
DECLARE @strBlueName varchar(21)

SET @strWhiteName = NULL
SET @strBlueName = NULL

IF @byType = 1
BEGIN
	SELECT @strWhiteName = IDName FROM KNIGHTS WHERE IDNum = @shWhite
	SELECT @strBlueName = IDName FROM KNIGHTS WHERE IDNum = @shBlue
	UPDATE KNIGHTS SET nWarEnemyID = @shBlue, strEnemyName = @strBlueName WHERE IDNum = @shWhite
	UPDATE KNIGHTS SET nWarEnemyID = @shWhite, strEnemyName = @strWhiteName WHERE IDNum = @shBlue
END
ELSE IF @byType = 2
BEGIN
	UPDATE KNIGHTS SET byOldWarResult = 2, nLose = nLose+1, nWarEnemyID = 0 WHERE IDNum = @shWhite	-- lose team
	UPDATE KNIGHTS SET byOldWarResult = 1, nVictory = nVictory+1, nWarEnemyID = 0 WHERE IDNum = @shBlue	-- victory team
END
GO

-- ==== 8_CreateStoredProc_UPDATE_PERSONAL_RANK.sql ====
CREATE PROCEDURE [UPDATE_PERSONAL_RANK]

AS

-- Drop temp work tables if they weren't cleaned up
IF exists (select * from sysobjects where id = object_id(N'[dbo].[KPERSONAL_RANK]') and OBJECTPROPERTY(id, N'IsUserTable') = 1)
DROP TABLE [dbo].[KPERSONAL_RANK]

IF exists (select * from sysobjects where id = object_id(N'[dbo].[EPERSONAL_RANK]') and OBJECTPROPERTY(id, N'IsUserTable') = 1)
DROP TABLE [dbo].[EPERSONAL_RANK]

-- create temp work tables
CREATE TABLE [KPERSONAL_RANK]
(
    [nRank] [int] IDENTITY (1, 1) NOT NULL,
    [strUserID] varchar(21) NOT NULL,
    [LoyaltyMonthly] int NOT NULL,
    [Loyalty] int NOT NULL,
    [nRankUP] int NOT NULL
) ON [PRIMARY]

CREATE TABLE [EPERSONAL_RANK]
(
    [nRank] [int] IDENTITY (1, 1) NOT NULL,
    [strUserID] varchar(21) NOT NULL,
    [LoyaltyMonthly] int NOT NULL,
    [Loyalty] int NOT NULL,
    [nRankUP] int NOT NULL
) ON [PRIMARY]

-- populate temp tables
INSERT  KPERSONAL_RANK
    SELECT TOP 100
        strUserID, LoyaltyMonthly, Loyalty, 101
    FROM USERDATA
    WHERE
        Nation = 1 AND
        Authority NOT IN(0,250,255)
    ORDER BY LoyaltyMonthly desc, Loyalty desc

INSERT  EPERSONAL_RANK
    SELECT TOP 100
        strUserID, LoyaltyMonthly, Loyalty, 101
    FROM USERDATA
    WHERE
        Nation = 2 AND
        Authority NOT IN(0,250,255)
    ORDER BY LoyaltyMonthly desc, Loyalty desc

UPDATE KPERSONAL_RANK SET
    nRankUP = R.nRank - KPERSONAL_RANK.nRank
FROM USER_PERSONAL_RANK R
WHERE R.strKarusUserID = KPERSONAL_RANK.strUserID

UPDATE EPERSONAL_RANK SET
    nRankUP = R.nRank - EPERSONAL_RANK.nRank
FROM USER_PERSONAL_RANK R
WHERE R.strElmoUserID = EPERSONAL_RANK.strUserID

DECLARE @tUpdateDate smalldatetime
SET @tUpdateDate = GETUTCDATE()

-- Remove old ranking records
--BEGIN TRAN
DELETE FROM USER_PERSONAL_RANK WHERE UpdateDate < @tUpdateDate
--COMMIT TRAN

-- Note:  nElmoCheck and nKarusCheck appear to be unused, but were populated in the original script.
INSERT USER_PERSONAL_RANK
    SELECT
        E.nRank,
        CASE
            WHEN E.nRank = 1 THEN 'Gold Knight'
            WHEN E.nRank >= 2 AND E.nRank <= 4 THEN 'Silver Knight'
            WHEN E.nRank >= 5 AND E.nRank <= 9 THEN 'Mirage Knight'
            WHEN E.nRank >= 10 AND E.nRank <= 25 THEN 'Shadow Knight'
            WHEN E.nRank >= 26 AND E.nRank <= 50 THEN 'Mist Knight'
            ELSE 'Training Knight'
        END,
        E.nRankUP, E.strUserID, E.LoyaltyMonthly, 1,
        K.nRankUP, K.strUserID, K.LoyaltyMonthly, 1,
        CASE
            WHEN E.nRank = 1 THEN 1000000
            WHEN E.nRank >= 2 AND E.nRank <= 4 THEN 700000
            WHEN E.nRank >= 5 AND E.nRank <= 9 THEN 500000
            WHEN E.nRank >= 10 AND E.nRank <= 25 THEN 300000
            WHEN E.nRank >= 26 AND E.nRank <= 50 THEN 100000
            ELSE 50000
        END,
        @tUpdateDate, 0, 0
    FROM EPERSONAL_RANK E, KPERSONAL_RANK K
    WHERE E.nRank = K.nRank
    ORDER BY E.nRank

-- drop the temp tables
IF exists (select * from sysobjects where id = object_id(N'[dbo].[KPERSONAL_RANK]') and OBJECTPROPERTY(id, N'IsUserTable') = 1)
DROP TABLE [dbo].[KPERSONAL_RANK]

IF exists (select * from sysobjects where id = object_id(N'[dbo].[EPERSONAL_RANK]') and OBJECTPROPERTY(id, N'IsUserTable') = 1)
DROP TABLE [dbo].[EPERSONAL_RANK]
GO

-- ==== 8_CreateStoredProc_UPDATE_PREMIUM_SERVICE_USER.sql ====
CREATE PROCEDURE [UPDATE_PREMIUM_SERVICE_USER]
	@AccountID varchar(21),
	@Days smallint
AS
RETURN 0
GO

-- ==== 8_CreateStoredProc_UPDATE_SAVED_MAGIC.sql ====
/****** Object:  Stored Procedure dbo.UPDATE_SAVED_MAGIC    Script Date: 6/6/2006 6:03:34 PM ******/


-- Created by Samma 
-- 2003.07.04

CREATE  PROCEDURE [UPDATE_SAVED_MAGIC]
@strCharID 	varchar(21),
@Skill1		int,
@During1	smallint,
@Skill2		int,
@During2	smallint,
@Skill3		int,
@During3	smallint,
@Skill4		int,
@During4	smallint,
@Skill5		int,
@During5	smallint,
@Skill6		int,
@During6	smallint,
@Skill7		int,
@During7	smallint,
@Skill8		int,
@During8	smallint,
@Skill9		int,
@During9	smallint,
@Skill10		int,
@During10	smallint
AS

DECLARE @Row smallint
SET	@Row = 0

	SELECT @Row = COUNT(*) FROM USER_SAVED_MAGIC WHERE strCharID = @strCharID
	IF @Row = 0
	BEGIN
		INSERT INTO USER_SAVED_MAGIC (strCharID, nSkill1, nDuring1, nSkill2, nDuring2, nSkill3, nDuring3, nSkill4, nDuring4, nSkill5, nDuring5, nSkill6, nDuring6, nSkill7, nDuring7, nSkill8, nDuring8, nSkill9, nDuring9, nSkill10, nDuring10 )
					   VALUES (@strCharID, @Skill1, @During1, @Skill2, @During2, @Skill3, @During3, @Skill4, @During4, @Skill5, @During5, @Skill6, @During6, @Skill7, @During7, @Skill8, @During8, @Skill9, @During9, @Skill10, @During10 )
		RETURN
	END

	UPDATE	USER_SAVED_MAGIC
	SET
		nSkill1 = @Skill1,
		nDuring1 = @During1,
		nSkill2 = @Skill2,
		nDuring2 = @During2,
		nSkill3 = @Skill3,
		nDuring3 = @During3,
		nSkill4 = @Skill4,
		nDuring4 = @During4,
		nSkill5 = @Skill5,
		nDuring5 = @During5,
		nSkill6 = @Skill6,
		nDuring6 = @During6,
		nSkill7 = @Skill7,
		nDuring7 = @During7,
		nSkill8 = @Skill8,
		nDuring8 = @During8,
		nSkill9 = @Skill9,
		nDuring9 = @During9,
		nSkill10 = @Skill10,
		nDuring10 = @During10
	WHERE	strCharID = @strCharID
GO

-- ==== 8_CreateStoredProc_UPDATE_SIEGE.sql ====
/****** Object:  Stored Procedure dbo.UPDATE_SIEGE    Script Date: 6/6/2006 6:03:34 PM ******/

-- sungyong 2003.6.26 create

CREATE PROCEDURE [UPDATE_SIEGE]
@sCastleIndex		smallint,
@sKnightsIndex		smallint,
@byWarType		tinyint,
@byUpdateType		tinyint,
@byWarDay		tinyint,
@byWarTime		tinyint,
@byWarMinute		tinyint

AS


IF @byUpdateType = 1		-- 성주뽑기에서 성주로 승격됨, 공성전, 기습에 의한 공성전
BEGIN
	UPDATE KNIGHTS_SIEGE_WARFARE SET sMasterKnights = @sKnightsIndex, bySiegeType = @byWarType, 
		byWarDay = @byWarDay, byWarTime = @byWarTime, byWarMinute = @byWarMinute,
		sChallengeList_1 = 0, sChallengeList_2 = 0, sChallengeList_3 = 0,
		sChallengeList_4 = 0, sChallengeList_5 = 0, sChallengeList_6 = 0,
		sChallengeList_7 = 0, sChallengeList_8 = 0, sChallengeList_9 = 0,
		sChallengeList_10 = 0
	 WHERE sCastleIndex = @sCastleIndex
END
ELSE IF @byUpdateType = 2	-- 도전자 선택
BEGIN
	UPDATE KNIGHTS_SIEGE_WARFARE SET bySiegeType = @byWarType, 
		byWarDay = @byWarDay, byWarTime = @byWarTime, byWarMinute = @byWarMinute,
		sChallengeList_1 = sMasterKnights, sChallengeList_2 = @sKnightsIndex, sChallengeList_3 = 0,
		sChallengeList_4 = 0, sChallengeList_5 = 0, sChallengeList_6 = 0,
		sChallengeList_7 = 0, sChallengeList_8 = 0, sChallengeList_9 = 0,	sChallengeList_10 = 0
	 WHERE sCastleIndex = @sCastleIndex
END
GO

-- ==== 8_CreateStoredProc_UPDATE_SIEGE_CHALLENGER.sql ====
/****** Object:  Stored Procedure dbo.UPDATE_SIEGE_CHALLENGER    Script Date: 6/6/2006 6:03:34 PM ******/

-- sungyong 2003.7.2 create

CREATE PROCEDURE [UPDATE_SIEGE_CHALLENGER]
@sCastleIndex		smallint,
@strChallengerList	varchar(50)

AS


UPDATE KNIGHTS_SIEGE_WARFARE SET strChallengeList = @strChallengerList
	 WHERE sCastleIndex = @sCastleIndex
GO

-- ==== 8_CreateStoredProc_UPDATE_SIEGE_CHALLENGER2.sql ====
/****** Object:  Stored Procedure dbo.UPDATE_SIEGE_CHALLENGER2    Script Date: 6/6/2006 6:03:34 PM ******/

-- sungyong 2003.11.26 create

CREATE PROCEDURE [UPDATE_SIEGE_CHALLENGER2]
@sCastleIndex		smallint,
@sKnights_1		smallint,
@sKnights_2		smallint,
@sKnights_3		smallint,
@sKnights_4		smallint,
@sKnights_5		smallint,
@sKnights_6		smallint,
@sKnights_7		smallint,
@sKnights_8		smallint,
@sKnights_9		smallint,
@sKnights_10		smallint,
@strChallengerList	varchar(50)

AS


UPDATE KNIGHTS_SIEGE_WARFARE SET strChallengeList = @strChallengerList,
					       sRequestList_1 = @sKnights_1,  
					       sRequestList_2 = @sKnights_2,
					       sRequestList_3 = @sKnights_3,
					       sRequestList_4 = @sKnights_4,
					       sRequestList_5 = @sKnights_5,
					       sRequestList_6 = @sKnights_6,
					       sRequestList_7 = @sKnights_7,
					       sRequestList_8 = @sKnights_8,
					       sRequestList_9 = @sKnights_9,
					       sRequestList_10 = @sKnights_10
	 WHERE sCastleIndex = @sCastleIndex
GO

-- ==== 8_CreateStoredProc_UPDATE_SIEGE_DECIDE_CHALLENGER.sql ====
/****** Object:  Stored Procedure dbo.UPDATE_SIEGE_DECIDE_CHALLENGER    Script Date: 6/6/2006 6:03:34 PM ******/


-- sungyong 2003.7.2 create
-- modified 2003.11.26 sungyong

CREATE PROCEDURE [UPDATE_SIEGE_DECIDE_CHALLENGER]
@sCastleIndex		smallint,
@sKnights_1		smallint,
@sKnights_2		smallint,
@sKnights_3		smallint,
@sKnights_4		smallint,
@sKnights_5		smallint,
@sKnights_6		smallint,
@sKnights_7		smallint,
@sKnights_8		smallint,
@sKnights_9		smallint,
@sKnights_10		smallint

AS


UPDATE KNIGHTS_SIEGE_WARFARE SET sChallengeList_1 = @sKnights_1,  
					       sChallengeList_2 = @sKnights_2,
					       sChallengeList_3 = @sKnights_3,
					       sChallengeList_4 = @sKnights_4,
					       sChallengeList_5 = @sKnights_5,
					       sChallengeList_6 = @sKnights_6,
					       sChallengeList_7 = @sKnights_7,
					       sChallengeList_8 = @sKnights_8,
					       sChallengeList_9 = @sKnights_9,
					       sChallengeList_10 = @sKnights_10,
					       sRequestList_1 = 0,  
					       sRequestList_2 = 0,
					       sRequestList_3 = 0,
					       sRequestList_4 = 0,
					       sRequestList_5 = 0,
					       sRequestList_6 = 0,
					       sRequestList_7 = 0,
					       sRequestList_8 = 0,
					       sRequestList_9 = 0,
					       sRequestList_10 = 0,
					       strChallengeList = NULL	
	 WHERE sCastleIndex = @sCastleIndex
GO

-- ==== 8_CreateStoredProc_UPDATE_USER_DATA.sql ====
/****** Object:  Stored Procedure dbo.UPDATE_USER_DATA    Script Date: 6/6/2006 6:03:32 PM ******/


-- sungyong 2003.04.09
-- modifed by sungyong 2004.01.30
-- modifed by arycoat 2004.04.22 : 월간기여도(LoyaltyMonthly) 추가
-- modifed by sungyong 2004.04.29 : 업데이트시간추가

CREATE  PROCEDURE [UPDATE_USER_DATA]
	@id 		varchar(21),
	@Nation	tinyint,
	@Race		tinyint,
	@Class		smallint,
	@HairColor	tinyint,
	@Rank		tinyint,
	@Title		tinyint,
	@Level		tinyint,
	@Exp		int,
	@Loyalty	int,
	@Face		tinyint, 
	@City		tinyint,	
	@Knights	smallint,
	@Fame		tinyint,
	@Hp		smallint,
	@Mp		smallint, 
	@Sp		smallint,
	@Str		tinyint,
	@Sta		tinyint,
	@Dex		tinyint,
	@Intel		tinyint,
	@Cha		tinyint,
	@Authority	tinyint,
	@Points		tinyint,	
	@Gold		int,
	@Zone		tinyint,
	@Bind		smallint,
	@PX		int,
	@PZ		int,
	@PY		int,
	@dwTime	int,
	@QuestTotal     smallint,
	@strSkill	varchar(20),
	@strItem	varchar(400),
	@strSerial	varchar(400),
	@strQuest	varchar(400),
	@MannerPoint   int,
	@LoyaltyMonthly	int
AS

DECLARE @KnightsIndex smallint

IF @Zone > 2		-- battle zone user
BEGIN
	SELECT @KnightsIndex=Knights FROM USERDATA WHERE strUserId=@id
	IF @KnightsIndex = -1	-- expel user
	BEGIN
		SET @Knights = 0
		SET @Fame = 0
	END
END

UPDATE	USERDATA
Set
	Nation		= @Nation,
	Race		= @Race,
	Class		= @Class,
	HairColor	= @HairColor,
	Rank		= @Rank,
	Title		= @Title,
	[Level]		= @Level,
	[Exp]		= @Exp,
	Loyalty		= @Loyalty,
	Face		= @Face, 
	City		= @City,	
	Knights		= @Knights,
	Fame		= @Fame,
	Hp		= @Hp,
	Mp		= @Mp, 
	Sp		= @Sp,
	Strong		= @Str,
	Sta		= @Sta,
	Dex		= @Dex,
	Intel		= @Intel,
	Cha		= @Cha,
	Authority	= @Authority,
	Points		= @Points,
	Gold		= @Gold,
	[Zone]		= @Zone,
	Bind		= @Bind,
	PX		= @PX,
	PZ		= @PZ,
	PY		= @PY,
	dwTime		= @dwTime,
	strSkill		= @strSkill,
	strItem		= @strItem,
	strSerial		= @strSerial,	-- 2002 11. 12 
	sQuestCount	= @QuestTotal,	-- 2003.04.09
	strQuest		= @strQuest,	-- 2003.04.09
	MannerPoint 	= @MannerPoint,	-- 2004.01.30
	LoyaltyMonthly	= @LoyaltyMonthly,	-- 2004.04.22
	UpdateTime       = getdate()
WHERE	strUserId	= @id
GO

-- ==== 8_CreateStoredProc_UPDATE_WAREHOUSE.sql ====
/****** Object:  Stored Procedure dbo.UPDATE_WAREHOUSE    Script Date: 6/6/2006 6:03:34 PM ******/



CREATE  PROCEDURE [UPDATE_WAREHOUSE]
	@accountid 		varchar(21),
	@Money		int,
	@dwTime		int,
	@strItem		varchar(1600),
	@strSerial		varchar(1600)
AS
UPDATE	WAREHOUSE
Set
	nMoney		= @Money,
	dwTime		= @dwTime,
	WarehouseData	= @strItem,
	strSerial		= @strSerial
WHERE	strAccountID	= @accountid
GO

-- ==== 8_CreateStoredProc_USER_KNIGHTS_RATING_UPDATE.sql ====
CREATE PROCEDURE [USER_KNIGHTS_RATING_UPDATE] 

AS

SET NOCOUNT ON

-- drop any existing temp tables
IF exists (select * from sysobjects where id = object_id(N'[dbo].[KUSER_RATING]') and OBJECTPROPERTY(id, N'IsUserTable') = 1)
DROP TABLE [dbo].[KUSER_RATING]

IF exists (select * from sysobjects where id = object_id(N'[dbo].[EUSER_RATING]') and OBJECTPROPERTY(id, N'IsUserTable') = 1)
DROP TABLE [dbo].[EUSER_RATING]

-- create temp working tables
CREATE TABLE [dbo].[KUSER_RATING] (
    [nRank] [int] IDENTITY (1, 1) NOT NULL ,
    [strUserID] [varchar] (21) NULL,
    [strKnightsName] [varchar] (21) NULL ,
    [nLoyalty] [int] NULL ,
) ON [PRIMARY]

CREATE TABLE [dbo].[EUSER_RATING] (
    [nRank] [int] IDENTITY (1, 1) NOT NULL ,
    [strUserID] [varchar] (21) NULL,
    [strKnightsName] [varchar] (21) NULL ,
    [nLoyalty] [int] NULL ,
) ON [PRIMARY]

-- KARUS User
INSERT INTO KUSER_RATING
    SELECT TOP 100
        USERDATA.strUserId, KNIGHTS.IDName, USERDATA.Loyalty
    FROM USERDATA
    INNER JOIN KNIGHTS ON
        USERDATA.Knights = KNIGHTS.IDNum
    WHERE
        USERDATA.Nation = 1 AND
        USERDATA.City <> 255 AND
        Authority NOT IN(0, 250, 255)
    ORDER BY USERDATA.Loyalty DESC, USERDATA.LoyaltyMonthly DESC

-- ELMO User
INSERT INTO EUSER_RATING 
    SELECT TOP 100
        USERDATA.strUserId, KNIGHTS.IDName, USERDATA.Loyalty
    FROM USERDATA
    INNER JOIN KNIGHTS ON
        USERDATA.Knights = KNIGHTS.IDNum
    WHERE
        USERDATA.Nation = 2 AND
        USERDATA.City <> 255 AND
        Authority NOT IN(0, 250, 255)
    ORDER BY
        USERDATA.Loyalty DESC,
        USERDATA.LoyaltyMonthly DESC

CREATE INDEX [IX_rating_rank] ON [dbo].[KUSER_RATING]([nRank]) ON [PRIMARY]
CREATE INDEX [IX_rating_rank] ON [dbo].[EUSER_RATING]([nRank]) ON [PRIMARY]

-- USER_KNIGHTS_RANK Update Table
DECLARE @strCharID varchar(21)
DECLARE @strKnightsName varchar(21)
DECLARE @nIndex smallint
DECLARE @nLoyalty int

SET @strCharID = NULL
SET @strKnightsName = NULL
SET @nIndex = 0
SET @nLoyalty = 0

-- Karus UPDATE
DECLARE job1 CURSOR FOR
    SELECT
        nRank, strUserID, strKnightsName, nLoyalty
    FROM KUSER_RATING

OPEN job1
FETCH NEXT FROM job1
INTO @nIndex, @strCharID, @strKnightsName, @nLoyalty
WHILE @@fetch_status = 0 
BEGIN
    UPDATE USER_KNIGHTS_RANK SET
        strKarusUserID = @strCharID,
        strKarusKnightsName = @strKnightsName,
        nKarusLoyalty = @nLoyalty,
        isClaimedKarus = 0
    WHERE shIndex = @nIndex
            
    FETCH NEXT FROM job1
    INTO @nIndex, @strCharID, @strKnightsName, @nLoyalty
END
CLOSE job1
DEALLOCATE job1

-- ElMorad UPDATE
DECLARE job2 CURSOR FOR
    SELECT
        nRank, strUserID, strKnightsName, nLoyalty
    FROM EUSER_RATING

OPEN job2
FETCH NEXT FROM job2
INTO @nIndex, @strCharID, @strKnightsName, @nLoyalty
WHILE @@fetch_status = 0 
BEGIN
    UPDATE USER_KNIGHTS_RANK SET
        strElmoUserID = @strCharID,
        strElmoKnightsName = @strKnightsName,
        nElmoLoyalty = @nLoyalty,
        isClaimedElmo = 0
    WHERE shIndex = @nIndex
            
    FETCH NEXT FROM job2
    INTO @nIndex, @strCharID, @strKnightsName, @nLoyalty
END
CLOSE job2
DEALLOCATE job2

-- clean up temp tables
IF exists (select * from sysobjects where id = object_id(N'[dbo].[KUSER_RATING]') and OBJECTPROPERTY(id, N'IsUserTable') = 1)
DROP TABLE [dbo].[KUSER_RATING]

IF exists (select * from sysobjects where id = object_id(N'[dbo].[EUSER_RATING]') and OBJECTPROPERTY(id, N'IsUserTable') = 1)
DROP TABLE [dbo].[EUSER_RATING]

SET NOCOUNT OFF
GO
