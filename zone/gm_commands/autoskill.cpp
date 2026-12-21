/*	EQEmu: EQEmulator

	Copyright (C) 2001-2026 EQEmu Development Team

	This program is free software; you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation; either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program. If not, see <http://www.gnu.org/licenses/>.
*/
#include "zone/client.h"

namespace {

struct AutoSkillEntry {
	EQ::skills::SkillType skill;
	const char *display_name;
};

constexpr AutoSkillEntry kAutoSkillEntries[] = {
	{ EQ::skills::SkillKick,        "Kick" },
	{ EQ::skills::SkillBash,        "Bash" },
	{ EQ::skills::SkillBackstab,    "Backstab" },
	{ EQ::skills::SkillFrenzy,      "Frenzy" },
	{ EQ::skills::SkillFlyingKick,  "Flying Kick" },
	{ EQ::skills::SkillDragonPunch, "Dragon Punch" },
	{ EQ::skills::SkillEagleStrike, "Eagle Strike" },
	{ EQ::skills::SkillTigerClaw,   "Tiger Claw" },
	{ EQ::skills::SkillRoundKick,   "Round Kick" },
};

std::string NormalizeSkillInput(const std::string &input)
{
	std::string out;
	out.reserve(input.size());
	for (unsigned char ch : input) {
		if (ch != ' ' && ch != '_' && ch != '-') {
			out.push_back(static_cast<char>(std::tolower(ch)));
		}
	}
	return out;
}

EQ::skills::SkillType ParseAutoSkillName(const std::string &input)
{
	const std::string norm = NormalizeSkillInput(input);
	if (norm == "kick") {
		return EQ::skills::SkillKick;
	}
	if (norm == "bash" || norm == "slam") {
		return EQ::skills::SkillBash;
	}
	if (norm == "backstab" || norm == "bs") {
		return EQ::skills::SkillBackstab;
	}
	if (norm == "frenzy") {
		return EQ::skills::SkillFrenzy;
	}
	if (norm == "flyingkick" || norm == "fk") {
		return EQ::skills::SkillFlyingKick;
	}
	if (norm == "dragonpunch" || norm == "dp" || norm == "tailrake" || norm == "tr") {
		return EQ::skills::SkillDragonPunch;
	}
	if (norm == "eaglestrike" || norm == "es") {
		return EQ::skills::SkillEagleStrike;
	}
	if (norm == "tigerclaw" || norm == "tc") {
		return EQ::skills::SkillTigerClaw;
	}
	if (norm == "roundkick" || norm == "rk") {
		return EQ::skills::SkillRoundKick;
	}
	return EQ::skills::SkillCount;
}

std::string GetDisplaySkillName(Client *c, EQ::skills::SkillType skill)
{
	if (skill == EQ::skills::SkillDragonPunch && c->GetRace() == Race::Iksar) {
		return "Tail Rake";
	}
	if (skill == EQ::skills::SkillBash && !c->MaxSkill(EQ::skills::SkillBash)) {
		return "Slam";
	}
	return EQ::skills::GetSkillName(skill);
}

void ShowAutoSkillStatus(Client *c)
{
	std::vector<std::string> active;
	if (c->GetAutoSkill() != EQ::skills::SkillCount) {
		active.push_back(GetDisplaySkillName(c, c->GetAutoSkill()));
	}
	if (c->GetAutoTigerClaw() && c->ClientVersion() >= EQ::versions::ClientVersion::RoF2) {
		active.push_back(GetDisplaySkillName(c, EQ::skills::SkillTigerClaw));
	}

	c->Message(
		Chat::White,
		fmt::format(
			"Current auto-skill: {}",
			active.empty() ? "None" : Strings::Join(active, ", ")
		).c_str()
	);

	std::vector<std::string> available;
	for (const auto &entry : kAutoSkillEntries) {
		if (c->CanUseAutoSkill(entry.skill)) {
			available.push_back(GetDisplaySkillName(c, entry.skill));
		}
	}

	if (available.empty()) {
		c->Message(Chat::White, "You do not have any eligible combat skills for #autoskill.");
	} else {
		c->Message(
			Chat::White,
			fmt::format("Available skills: {}", Strings::Join(available, ", ")).c_str()
		);
	}

	c->Message(Chat::White, "Usage: #autoskill <skill name> | #autoskill off");
}

} // namespace

void command_autoskill(Client *c, const Seperator *sep)
{
	if (!RuleB(Combat, EnableAutoSkill)) {
		c->Message(Chat::Red, "Auto-skill is currently disabled on this server.");
		return;
	}

	if (!sep->argnum || !strcasecmp(sep->arg[1], "help") || !strcasecmp(sep->arg[1], "status") || !strcasecmp(sep->arg[1], "list")) {
		ShowAutoSkillStatus(c);
		return;
	}

	if (!strcasecmp(sep->arg[1], "off") || !strcasecmp(sep->arg[1], "clear") || !strcasecmp(sep->arg[1], "none")) {
		c->ClearAutoSkill();
		c->Message(Chat::White, "Auto-skill has been disabled.");
		return;
	}

	std::string arg = sep->argplus[1];
	Strings::Trim(arg);
	const EQ::skills::SkillType skill = ParseAutoSkillName(arg);
	if (skill == EQ::skills::SkillCount) {
		c->Message(Chat::Red, fmt::format("Unknown combat skill '{}'.", arg).c_str());
		ShowAutoSkillStatus(c);
		return;
	}

	if (!c->CanUseAutoSkill(skill)) {
		c->Message(
			Chat::Red,
			fmt::format("You cannot use {} with #autoskill.", GetDisplaySkillName(c, skill)).c_str()
		);
		return;
	}

	const bool is_unlinked_tc = (
		c->ClientVersion() >= EQ::versions::ClientVersion::RoF2 &&
		skill == EQ::skills::SkillTigerClaw
	);
	const bool already_enabled = is_unlinked_tc ? c->GetAutoTigerClaw() : (c->GetAutoSkill() == skill);

	if (already_enabled) {
		c->ClearAutoSkill(skill);
		c->Message(
			Chat::White,
			fmt::format("Auto-skill disabled for {}.", GetDisplaySkillName(c, skill)).c_str()
		);
	} else {
		c->SetAutoSkill(skill);
		c->Message(
			Chat::White,
			fmt::format("Auto-skill enabled for {}.", GetDisplaySkillName(c, skill)).c_str()
		);
	}
}
