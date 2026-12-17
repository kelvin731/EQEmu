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
#pragma once

#include "common/types.h"
#include "loginserver/login_types.h"
#include "loginserver/login_server.h"

#include <string>

extern LoginServer server;
extern Database database;

class AccountManagement {
public:
	static uint64 CreateLoginServerAccount(LoginAccountContext c);
	static uint64 CheckLoginserverUserCredentials(LoginAccountContext c);
	static bool UpdateLoginserverUserCredentials(LoginAccountContext c);
	static uint64 CheckExternalLoginserverUserCredentials(LoginAccountContext c);
	static bool UpdateLoginserverWorldAdminAccountPasswordByName(LoginAccountContext c);
	static uint64 HealthCheckUserLogin();

	// one-time login tickets (token login)
	struct LoginTicketResult {
		uint64      account_id = 0;
		std::string token;
		std::string error;
	};
	static constexpr const char *TICKET_PASSWORD_PREFIX = "tok:";
	static constexpr int         TICKET_TTL_SECONDS     = 60;
	// validates credentials and issues a single-use ticket, returns empty string on failure
	static std::string CreateLoginTicket(LoginAccountContext c, const std::string &ip_address, int ttl_seconds = TICKET_TTL_SECONDS);
	// trusted internal issuance by username (e.g. behind OIDC/Authelia bridge), optionally auto-creating the account
	static LoginTicketResult IssueLoginTicketForUsername(
		const std::string &username,
		const std::string &ip_address,
		bool auto_create = false,
		int ttl_seconds = TICKET_TTL_SECONDS
	);
	// consumes a ticket, returns account id (0 on failure) and fills account_name/source_loginserver
	static uint64 RedeemLoginTicket(
		const std::string &username,
		const std::string &token,
		std::string &account_name,
		std::string &source_loginserver
	);

	static bool CreateLoginserverWorldAdminAccount(
		const std::string &username,
		const std::string &password,
		const std::string &email,
		const std::string &first_name = "",
		const std::string &last_name = "",
		const std::string &ip_address = ""
	);
};
