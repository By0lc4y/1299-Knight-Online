class_name Op
extends RefCounted
## KO 1298/1299 opcode'ları. Sunucu kaynağındaki packets.h ile aynı olmalı.

# --- Login sunucusu ---
const LS_VERSION_REQ := 0x01
const LS_DOWNLOADINFO_REQ := 0x02
const LS_CRYPTION := 0xF2
const LS_LOGIN_REQ := 0xF3
const LS_MGAME_LOGIN := 0xF4
const LS_SERVERLIST := 0xF5
const LS_NEWS := 0xF6

# LS_LOGIN_REQ cevap kodları
const AUTH_SUCCESS := 0x01
const AUTH_NOT_FOUND := 0x02
const AUTH_INVALID := 0x03
const AUTH_BANNED := 0x04
const AUTH_IN_GAME := 0x05
const AUTH_ERROR := 0x06
const AUTH_AGREEMENT := 0x0F
const AUTH_FAILED := 0xFF

# --- Game sunucusu ---
const WIZ_LOGIN := 0x01
const WIZ_NEW_CHAR := 0x02
const WIZ_DEL_CHAR := 0x03
const WIZ_SEL_CHAR := 0x04
const WIZ_SEL_NATION := 0x05
const WIZ_MOVE := 0x06
const WIZ_USER_INOUT := 0x07
const WIZ_ALLCHAR_INFO_REQ := 0x0C
const WIZ_GAMESTART := 0x0D
const WIZ_CHAT := 0x10
const WIZ_VERSION_CHECK := 0x2B
const WIZ_COMPRESS_PACKET := 0x42


static func auth_message(code: int) -> String:
	match code:
		AUTH_SUCCESS: return "Giriş başarılı"
		AUTH_NOT_FOUND: return "Hesap bulunamadı"
		AUTH_INVALID: return "Şifre hatalı"
		AUTH_BANNED: return "Hesap yasaklı"
		AUTH_IN_GAME: return "Hesap zaten oyunda"
		AUTH_AGREEMENT: return "Kullanıcı sözleşmesi onaylanmalı"
		_: return "Giriş başarısız (kod 0x%02X)" % code
