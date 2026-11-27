
-- ==== 1_CreateDatabase_KN_online.sql ====
/* Template Args:
   1. Database Name
 */
USE [master]
GO

CREATE DATABASE [KN_online]
GO
GO

-- ==== 2_CreateSchema_KN_online_knight.sql ====
/* Template Args:
   1. Schema Name
   2. Database Name
 */
USE [KN_online]
GO
CREATE SCHEMA [knight]
GO
GO

-- ==== 3_CreateUser_knight.sql ====
/* Template Args:
   1. User Name
   2. Default Schema Name
   3. Database name
 */
USE [KN_online]
GO
CREATE USER [knight] WITHOUT LOGIN WITH DEFAULT_SCHEMA=[knight]
GO
sys.sp_addrolemember @rolename = N'db_owner', @membername = N'knight'
GO
GO

-- ==== 4_CreateLogin_knight.sql ====
/* Template Args:
   1. Login Name
   2. Database Name
   3. Password
 */
USE [KN_online]
GO
CREATE LOGIN [knight] WITH PASSWORD=N'knight', DEFAULT_DATABASE=[KN_online], DEFAULT_LANGUAGE=[us_english], CHECK_EXPIRATION=OFF, CHECK_POLICY=OFF
GO
ALTER LOGIN [knight] ENABLE
GO
EXEC sys.sp_addsrvrolemember @loginame = N'knight', @rolename = N'sysadmin'
GO
EXEC sys.sp_addsrvrolemember @loginame = N'knight', @rolename = N'securityadmin'
GO
EXEC sys.sp_addsrvrolemember @loginame = N'knight', @rolename = N'serveradmin'
GO
EXEC sys.sp_addsrvrolemember @loginame = N'knight', @rolename = N'setupadmin'
GO
EXEC sys.sp_addsrvrolemember @loginame = N'knight', @rolename = N'processadmin'
GO
EXEC sys.sp_addsrvrolemember @loginame = N'knight', @rolename = N'diskadmin'
GO
EXEC sys.sp_addsrvrolemember @loginame = N'knight', @rolename = N'dbcreator'
GO
GO
