#pragma once

#include <atomic>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <unordered_map>

using AccountId = unsigned long long;
using Money = long long;

class BankOperationError : public std::runtime_error
{
public:
	using std::runtime_error::runtime_error;
};

class Bank
{
public:
	explicit Bank(Money cash);

	AccountId OpenAccount();
	Money CloseAccount(AccountId account);

	void DepositMoney(AccountId account, Money amount);
	void WithdrawMoney(AccountId account, Money amount);
	bool TryWithdrawMoney(AccountId account, Money amount);

	Money GetAccountBalance(AccountId account) const;
	Money GetCash() const;
	unsigned long long GetOperationsCount() const;

	void SendMoney(AccountId from, AccountId to, Money amount); // не хватает денег — BankOperationError
	[[nodiscard]] bool TrySendMoney(AccountId from, AccountId to, Money amount); // не хватает денег — false

private:
	struct AccountData
	{
		mutable std::mutex mutex;
		Money balance = 0;
	};

	mutable std::shared_mutex m_accountMutex;
	mutable std::mutex m_cashMutex;

	AccountId m_nextId = 1;
	Money m_cash;
	std::unordered_map<AccountId, AccountData> m_accounts;
	std::atomic<unsigned long long> m_countOperations{ 0 };
};