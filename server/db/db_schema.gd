class_name DBSchema
extends RefCounted
## Veritabanı tablolarının tanımı. Editör formları ve doğrulama buradan üretilir.
## Yeni alan eklemek için ilgili tablonun "fields" listesine satır eklemen yeterli;
## eski kayıtlar açılışta varsayılan değerle tamamlanır.
##
## Alan türleri:
##   int, float, string, text (çok satır), bool,
##   enum  (options: [..] — kayıtta seçeneğin sırası (0, 1, 2..) saklanır),
##   ref   (table: başka tablonun anahtarı), path (res:// dosya yolu)
## Ek özellikler: min, max, default, required, unique, readonly, hidden, hint

const NATIONS := ["Seçilmedi", "Ulus 1", "Ulus 2"]
const CLASSES := ["Savaşçı", "Okçu", "Büyücü", "Rahip"]
const CLASSES_ANY := ["Hepsi", "Savaşçı", "Okçu", "Büyücü", "Rahip"]

const TABLES := {
	"accounts": {
		"title": "Hesaplar",
		"key": "account",
		"label": "account",
		"fields": [
			{"name": "account", "type": "string", "required": true, "hint": "Giriş adı (büyük/küçük harf duyarsız)"},
			{"name": "nation", "type": "enum", "options": NATIONS, "default": 0},
			{"name": "authority", "type": "enum", "options": ["Oyuncu", "GM", "Yönetici"], "default": 0},
			{"name": "premium_hours", "type": "int", "min": 0, "default": 0},
			{"name": "banned", "type": "bool", "default": false},
			{"name": "online", "type": "bool", "default": false, "readonly": true},
			{"name": "created", "type": "string", "readonly": true},
			{"name": "salt", "type": "string", "hidden": true},
			{"name": "password_hash", "type": "string", "hidden": true},
		],
	},
	"characters": {
		"title": "Karakterler",
		"key": "id",
		"label": "name",
		"fields": [
			{"name": "id", "type": "int", "readonly": true},
			{"name": "account", "type": "ref", "table": "accounts", "required": true},
			{"name": "name", "type": "string", "required": true, "unique": true},
			{"name": "nation", "type": "enum", "options": NATIONS, "default": 1},
			{"name": "class", "type": "enum", "options": CLASSES, "default": 0},
			{"name": "level", "type": "int", "min": 1, "max": 100, "default": 1},
			{"name": "exp", "type": "int", "min": 0, "default": 0},
			{"name": "gold", "type": "int", "min": 0, "default": 0},
			{"name": "zone", "type": "ref", "table": "zones", "default": 1},
			{"name": "pos_x", "type": "float", "default": 0.0},
			{"name": "pos_z", "type": "float", "default": 0.0},
			{"name": "hp", "type": "int", "min": 0, "default": 100},
			{"name": "mp", "type": "int", "min": 0, "default": 50},
			{"name": "str", "type": "int", "min": 0, "default": 10},
			{"name": "sta", "type": "int", "min": 0, "default": 10},
			{"name": "dex", "type": "int", "min": 0, "default": 10},
			{"name": "int", "type": "int", "min": 0, "default": 10},
			{"name": "wis", "type": "int", "min": 0, "default": 10},
			{"name": "stat_points", "type": "int", "min": 0, "default": 0},
			{"name": "skill_points", "type": "int", "min": 0, "default": 0},
			{"name": "created", "type": "string", "readonly": true},
		],
	},
	"items": {
		"title": "Itemler",
		"key": "id",
		"label": "name",
		"fields": [
			{"name": "id", "type": "int", "readonly": true},
			{"name": "name", "type": "string", "required": true},
			{"name": "kind", "type": "enum", "options": ["Silah", "Zırh", "Takı", "Tüketilir", "Malzeme", "Görev"], "default": 0},
			{"name": "slot", "type": "enum", "options": ["Yok", "Sağ el", "Sol el", "İki el", "Kafa", "Gövde", "Bacak", "Eller", "Ayaklar", "Kolye", "Küpe", "Yüzük", "Kemer"], "default": 0},
			{"name": "required_level", "type": "int", "min": 1, "max": 100, "default": 1},
			{"name": "required_class", "type": "enum", "options": CLASSES_ANY, "default": 0},
			{"name": "damage", "type": "int", "min": 0, "default": 0},
			{"name": "defense", "type": "int", "min": 0, "default": 0},
			{"name": "attack_delay", "type": "float", "min": 0.0, "default": 1.0, "hint": "Saniye"},
			{"name": "range", "type": "float", "min": 0.0, "default": 2.0, "hint": "Metre"},
			{"name": "weight", "type": "int", "min": 0, "default": 0},
			{"name": "durability", "type": "int", "min": 0, "default": 0},
			{"name": "buy_price", "type": "int", "min": 0, "default": 0},
			{"name": "sell_price", "type": "int", "min": 0, "default": 0},
			{"name": "max_stack", "type": "int", "min": 1, "max": 9999, "default": 1},
			{"name": "icon", "type": "path", "default": ""},
			{"name": "model", "type": "path", "default": ""},
			{"name": "description", "type": "text", "default": ""},
		],
	},
	"skills": {
		"title": "Skiller",
		"key": "id",
		"label": "name",
		"fields": [
			{"name": "id", "type": "int", "readonly": true},
			{"name": "name", "type": "string", "required": true},
			{"name": "class", "type": "enum", "options": CLASSES_ANY, "default": 0},
			{"name": "required_level", "type": "int", "min": 1, "max": 100, "default": 1},
			{"name": "mana_cost", "type": "int", "min": 0, "default": 0},
			{"name": "cooldown", "type": "float", "min": 0.0, "default": 0.0, "hint": "Saniye"},
			{"name": "cast_time", "type": "float", "min": 0.0, "default": 0.0, "hint": "Saniye"},
			{"name": "range", "type": "float", "min": 0.0, "default": 2.0, "hint": "Metre"},
			{"name": "target", "type": "enum", "options": ["Kendi", "Düşman", "Dost", "Alan"], "default": 1},
			{"name": "damage", "type": "int", "min": 0, "default": 0},
			{"name": "effect", "type": "enum", "options": ["Yok", "Yavaşlatma", "Sersemletme", "Zehir", "İyileştirme", "Güçlendirme"], "default": 0},
			{"name": "effect_value", "type": "int", "default": 0},
			{"name": "effect_duration", "type": "float", "min": 0.0, "default": 0.0, "hint": "Saniye"},
			{"name": "icon", "type": "path", "default": ""},
			{"name": "description", "type": "text", "default": ""},
		],
	},
	"npcs": {
		"title": "NPC / Canavarlar",
		"key": "id",
		"label": "name",
		"fields": [
			{"name": "id", "type": "int", "readonly": true},
			{"name": "name", "type": "string", "required": true},
			{"name": "kind", "type": "enum", "options": ["Canavar", "Tüccar", "Görev", "Bekçi"], "default": 0},
			{"name": "level", "type": "int", "min": 1, "max": 100, "default": 1},
			{"name": "hp", "type": "int", "min": 1, "default": 100},
			{"name": "damage", "type": "int", "min": 0, "default": 0},
			{"name": "defense", "type": "int", "min": 0, "default": 0},
			{"name": "exp_reward", "type": "int", "min": 0, "default": 0},
			{"name": "gold_reward", "type": "int", "min": 0, "default": 0},
			{"name": "aggressive", "type": "bool", "default": false},
			{"name": "respawn_seconds", "type": "int", "min": 0, "default": 30},
			{"name": "zone", "type": "ref", "table": "zones", "default": 1},
			{"name": "pos_x", "type": "float", "default": 0.0},
			{"name": "pos_z", "type": "float", "default": 0.0},
			{"name": "model", "type": "path", "default": ""},
		],
	},
	"zones": {
		"title": "Bölgeler",
		"key": "id",
		"label": "name",
		"fields": [
			{"name": "id", "type": "int", "readonly": true},
			{"name": "name", "type": "string", "required": true, "unique": true},
			{"name": "map", "type": "path", "default": "", "hint": "Harita sahnesi (boşsa test zemini)"},
			{"name": "spawn_x", "type": "float", "default": 0.0},
			{"name": "spawn_z", "type": "float", "default": 0.0},
			{"name": "pvp", "type": "bool", "default": false},
			{"name": "min_level", "type": "int", "min": 1, "max": 100, "default": 1},
			{"name": "nation", "type": "enum", "options": ["Ortak", "Ulus 1", "Ulus 2"], "default": 0},
		],
	},
	"servers": {
		"title": "Sunucular",
		"key": "id",
		"label": "name",
		"fields": [
			{"name": "id", "type": "int", "readonly": true},
			{"name": "name", "type": "string", "required": true},
			{"name": "ip", "type": "string", "default": "127.0.0.1"},
		],
	},
}

## Oyun içeriği tabloları (projeyle birlikte dağıtılır, data/seed'e kaydedilebilir).
## Diğerleri (hesaplar, karakterler) oyuncu verisidir.
const CONTENT_TABLES := ["items", "skills", "npcs", "zones", "servers"]


static func table(name: String) -> Dictionary:
	return TABLES.get(name, {})


static func field(table_name: String, field_name: String) -> Dictionary:
	for f: Dictionary in table(table_name).get("fields", []):
		if f["name"] == field_name:
			return f
	return {}


static func default_value(f: Dictionary) -> Variant:
	if f.has("default"):
		return f["default"]
	match f["type"]:
		"int", "enum": return 0
		"float": return 0.0
		"bool": return false
		"ref": return null
		_: return ""
