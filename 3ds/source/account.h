#pragma once
#include "account_import.h"
enum { ACCOUNT_IDLE, ACCOUNT_BUSY, ACCOUNT_READY, ACCOUNT_ERROR };
bool accountLogin(const char* username, const char* password);
bool accountRefresh();
void accountPoll();
int accountState();
bool accountLoggedIn();
bool accountHasPreview();
const char* accountName();
const char* accountMessage();
AccountPreview accountPreview();
bool accountApply();
void accountLogout();
void accountExit();
