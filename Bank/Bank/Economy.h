#pragma once

#include <atomic>
#include <memory>
#include <vector>

#include "Bank.h"
#include "Wallet.h"
#include "participants/Participant.h"

class Economy
{
public:
	Economy(Money initialAmount, bool quiet);

	void RunSingle(int seconds);
	void RunParallel(int seconds);

	void CheckInvariants() const;
	unsigned long long GetOperationsCount() const;
	double GetExecutionTime() const;

private:
	void MakeParticipants();
	void DistributeCash();

	Bank m_bank;
	bool m_quiet;
	Money m_initialAmount;
	std::vector<std::unique_ptr<Participant>> m_participants;

	double m_executionTime = 0.0;
};