/*
	Loads settings from a TOML config file.
*/

// Report parse errors by return value instead of throwing.
#define TOML_EXCEPTIONS 0
#include "../../tomlplusplus/toml.hpp"

#include <sstream>
#include <string>

#include "main.h"
#include "tomlsets.h"

namespace
{

// Reads typed values. Missing keys fall back to a default; bad values are collected as errors.
class Reader
{
public:
	std::ostringstream errors;

	void Fail(const toml::node &node, const std::string &key, const std::string &expected)
	{
		errors << "Line " << node.source().begin.line << ": '" << key << "' must be " << expected << ".\n";
	}

	const toml::table *Table(const toml::table &parent, const char *key)
	{
		static const toml::table empty;
		const toml::node *node = parent.get(key);
		if(!node)
			return &empty;
		if(!node->is_table())
		{
			Fail(*node, key, "a [table]");
			return &empty;
		}
		return node->as_table();
	}

	// Returns NULL when the key is missing or isn't an array.
	const toml::array *Array(const toml::table &parent, const char *key, size_t maxItems)
	{
		const toml::node *node = parent.get(key);
		if(!node)
			return NULL;
		const toml::array *arr = node->as_array();
		if(!arr || arr->size() > maxItems)
		{
			Fail(*node, key, "a list with at most " + std::to_string(maxItems) + " entries");
			return NULL;
		}
		return arr;
	}

	int Int(const toml::table &t, const char *key, int def, int min, int max)
	{
		const toml::node *node = t.get(key);
		if(!node)
			return def;
		const toml::value<int64_t> *v = node->as_integer();
		if(!v || v->get() < min || v->get() > max)
		{
			Fail(*node, key, "a whole number from " + std::to_string(min) + " to " + std::to_string(max));
			return def;
		}
		return (int)v->get();
	}

	int Bool(const toml::table &t, const char *key, bool def)
	{
		const toml::node *node = t.get(key);
		if(!node)
			return def;
		if(!node->is_boolean())
		{
			Fail(*node, key, "true or false");
			return def;
		}
		return node->as_boolean()->get();
	}

	float Float(const toml::table &t, const char *key, float def)
	{
		const toml::node *node = t.get(key);
		if(!node)
			return def;
		if(!node->is_number())
		{
			Fail(*node, key, "a number");
			return def;
		}
		return (float)*node->value<double>();
	}

	void CopyString(const toml::node &node, const char *key, char *out, size_t size)
	{
		const toml::value<std::string> *v = node.as_string();
		if(!v || v->get().size() >= size)
		{
			Fail(node, key, "text of at most " + std::to_string(size - 1) + " characters");
			return;
		}
		strcpy(out, v->get().c_str());
	}

	template<size_t N>
	void String(const toml::table &t, const char *key, const char *def, char (&out)[N])
	{
		strcpy(out, def);
		const toml::node *node = t.get(key);
		if(node)
			CopyString(*node, key, out, N);
	}

	void Vector(const toml::table &t, const char *key, float (&out)[3])
	{
		const toml::node *node = t.get(key);
		if(!node)
			return;
		const toml::array *arr = node->as_array();
		bool ok = arr && arr->size() == 3;
		for(size_t i = 0; ok && i < 3; i++)
			ok = (*arr)[i].is_number();
		if(!ok)
		{
			Fail(*node, key, "three numbers, like [1.0, 2.0, 3.0]");
			return;
		}
		for(size_t i = 0; i < 3; i++)
			out[i] = (float)*(*arr)[i].value<double>();
	}

	void Color(const toml::table &t, const char *key, unsigned char &r, unsigned char &g, unsigned char &b)
	{
		const toml::node *node = t.get(key);
		if(!node)
			return;
		const toml::array *arr = node->as_array();
		bool ok = arr && arr->size() == 3;
		for(size_t i = 0; ok && i < 3; i++)
		{
			const toml::value<int64_t> *v = (*arr)[i].as_integer();
			ok = v && v->get() >= 0 && v->get() <= 255;
		}
		if(!ok)
		{
			Fail(*node, key, "three whole numbers from 0 to 255, like [255, 0, 0]");
			return;
		}
		r = (unsigned char)(*arr)[0].as_integer()->get();
		g = (unsigned char)(*arr)[1].as_integer()->get();
		b = (unsigned char)(*arr)[2].as_integer()->get();
	}
};

void ReadServer(Reader &r, const toml::table &server)
{
	r.String(server, "nickname", "root", settings.server.szNickname);
	r.String(server, "password", "", settings.server.szPassword);

	strcpy(settings.server.szAddr, "127.0.0.1");
	settings.server.iPort = 7777;

	const toml::node *node = server.get("address");
	if(!node)
		return;

	std::string addr = node->value_or(std::string());
	int port = 7777;
	size_t colon = addr.rfind(':');
	if(colon != std::string::npos)
	{
		std::string portText = addr.substr(colon + 1);
		bool digits = !portText.empty() && portText.size() <= 5 &&
			portText.find_first_not_of("0123456789") == std::string::npos;
		port = digits ? atoi(portText.c_str()) : 0;
		addr.resize(colon);
	}

	if(!node->is_string() || addr.empty() || addr.size() >= sizeof(settings.server.szAddr) || port < 1 || port > 65535)
	{
		r.Fail(*node, "address", "\"host:port\", like \"127.0.0.1:7777\"");
		return;
	}

	strcpy(settings.server.szAddr, addr.c_str());
	settings.server.iPort = port;
}

} // namespace

bool LoadTomlSettings(const char *szFile, std::string &error)
{
	toml::parse_result result = toml::parse_file(szFile);
	if(!result)
	{
		std::ostringstream msg;
		msg << "Line " << result.error().source().begin.line << ": " << result.error().description();
		error = msg.str();
		return false;
	}

	const toml::table &root = result.table();
	Reader r;

	settings.iConsole = r.Bool(root, "console", false);
	settings.runMode = (eRunModes)r.Int(root, "runmode", RUNMODE_NORMAL, RUNMODE_RCON, RUNMODE_FOLLOWPLAYERSVEHICLE);
	settings.iClassID = r.Int(root, "select_classid", 0, 0, INT_MAX);
	settings.iManualSpawn = r.Bool(root, "manual_spawn", true);
	settings.iPrintTimestamps = r.Bool(root, "print_timestamps", false);
	r.String(root, "client_version", "0.3.7", settings.szClientVersion);
	SetClientVersion();

	ReadServer(r, *r.Table(root, "server"));

	const toml::table &fps = *r.Table(root, "fps");
	settings.iUpdateStats = r.Bool(fps, "update_stats", true);
	settings.iMinFPS = r.Int(fps, "min", 20, 0, INT_MAX);
	settings.iMaxFPS = r.Int(fps, "max", 90, 0, INT_MAX);

	const toml::table &colors = *r.Table(root, "colors");
	settings.bChatColorBlue = 130;
	settings.bCMsgGreen = 130;
	settings.bCPAlertRed = 170;
	r.Color(colors, "chat", settings.bChatColorRed, settings.bChatColorGreen, settings.bChatColorBlue);
	r.Color(colors, "client_message", settings.bCMsgRed, settings.bCMsgGreen, settings.bCMsgBlue);
	r.Color(colors, "checkpoint_alert", settings.bCPAlertRed, settings.bCPAlertGreen, settings.bCPAlertBlue);

	const toml::table &follow = *r.Table(root, "follow");
	float offset[3] = { 3.0f, 0.0f, 0.0f };
	r.String(follow, "player", "", settings.szFollowingPlayerName);
	settings.iFollowingWithVehicleID = r.Int(follow, "vehicle_id", 0, 0, 65535);
	r.Vector(follow, "offset", offset);
	settings.fFollowXOffset = offset[0];
	settings.fFollowYOffset = offset[1];
	settings.fFollowZOffset = offset[2];

	const toml::table &intervals = *r.Table(root, "intervals");
	settings.uiSpamInterval = r.Int(intervals, "spam", 150, 0, INT_MAX);
	settings.uiFakeKillInterval = r.Int(intervals, "fakekill", 35, 0, INT_MAX);
	settings.uiLagInterval = r.Int(intervals, "lag", 20, 0, INT_MAX);
	settings.uiJoinFloodInterval = r.Int(intervals, "joinflood", 50, 0, INT_MAX);
	settings.uiChatFloodInterval = r.Int(intervals, "chatflood", 20, 0, INT_MAX);
	settings.uiClassFloodInterval = r.Int(intervals, "classflood", 30, 0, INT_MAX);
	settings.uiBulletFloodInterval = r.Int(intervals, "bulletflood", 25, 0, INT_MAX);

	const toml::table &log = *r.Table(root, "log");
	settings.uiObjectsLogging = r.Bool(log, "objects", false);
	settings.uiPickupsLogging = r.Bool(log, "pickups", false);
	settings.uiTextLabelsLogging = r.Bool(log, "textlabels", false);
	settings.uiTextDrawsLogging = r.Bool(log, "textdraws", false);

	const toml::table &sendrates = *r.Table(root, "sendrates");
	settings.uiForceCustomSendRates = r.Bool(sendrates, "force", false);
	iNetModeNormalOnfootSendRate = r.Int(sendrates, "onfoot", 40, 0, INT_MAX);
	iNetModeNormalIncarSendRate = r.Int(sendrates, "incar", 40, 0, INT_MAX);
	iNetModeFiringSendRate = r.Int(sendrates, "firing", 40, 0, INT_MAX);
	iNetModeSendMultiplier = r.Int(sendrates, "multiplier", 1, 0, INT_MAX);

	const toml::table &pos = *r.Table(root, "normal_pos");
	settings.fNormalModePos[0] = 325.35f;
	settings.fNormalModePos[1] = 2512.09f;
	settings.fNormalModePos[2] = 16.56f;
	r.Vector(pos, "position", settings.fNormalModePos);
	settings.fNormalModeRot = r.Float(pos, "rotation", 0.0f);
	settings.iNormalModePosForce = r.Bool(pos, "force", false);

	const toml::table &autorun = *r.Table(root, "autorun");
	settings.iAutorun = r.Bool(autorun, "enabled", false);
	if(const toml::array *commands = r.Array(autorun, "commands", MAX_AUTORUN_CMDS))
	{
		for(size_t i = 0; i < commands->size(); i++)
		{
			settings.autoRunCMDs[i].iExists = 1;
			r.CopyString((*commands)[i], "commands", settings.autoRunCMDs[i].szCMD, sizeof(settings.autoRunCMDs[i].szCMD));
		}
	}

	const toml::table &find = *r.Table(root, "find");
	settings.iFind = r.Bool(find, "enabled", true);
	if(const toml::array *rules = r.Array(find, "rules", MAX_FIND_ITEMS))
	{
		for(size_t i = 0; i < rules->size(); i++)
		{
			const toml::table *rule = (*rules)[i].as_table();
			// An empty search text would match every message.
			if(!rule || rule->get("text") == NULL || (*rule)["text"].value_or(std::string("x")).empty())
			{
				r.Fail((*rules)[i], "find.rules", "a [[find.rules]] entry with a non-empty 'text'");
				continue;
			}

			stFindItem &item = settings.findItems[i];
			item.iExists = 1;
			item.bBkRed = item.bBkGreen = item.bBkBlue = 255;
			r.String(*rule, "text", "", item.szFind);
			r.String(*rule, "say", "", item.szSay);
			r.Color(*rule, "bk_color", item.bBkRed, item.bBkGreen, item.bBkBlue);
			r.Color(*rule, "text_color", item.bTextRed, item.bTextGreen, item.bTextBlue);
		}
	}

	if(const toml::array *teleports = r.Array(root, "teleport", MAX_TELEPORT_ITEMS))
	{
		for(size_t i = 0; i < teleports->size(); i++)
		{
			const toml::table *entry = (*teleports)[i].as_table();
			if(!entry || !entry->contains("name") || !entry->contains("position"))
			{
				r.Fail((*teleports)[i], "teleport", "a [[teleport]] entry with 'name' and 'position'");
				continue;
			}

			settings.TeleportLocations[i].bCreated = 1;
			r.String(*entry, "name", "", settings.TeleportLocations[i].szName);
			r.Vector(*entry, "position", settings.TeleportLocations[i].fPosition);
		}
	}

	error = r.errors.str();
	return error.empty();
}
