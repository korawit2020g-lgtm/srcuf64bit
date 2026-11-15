#pragma once
#include <map>

namespace PlayerSave
{
    typedef unsigned long Id;
    typedef unsigned __int64 Ticket;

    // Caller serializes access with GLGaeaServer's existing PC lock.
    // In-memory reconnect fence, NOT a durable crash-recovery journal.
    class Directory
    {
        struct Snapshot
        {
            Id character;
            Ticket revision;
            bool storage, retry, started;
            Snapshot() : character(0), revision(0), storage(false), retry(false), started(false) {}
        };
        struct Account
        {
            Ticket required, covered, latest;
            std::map<Ticket, Snapshot> pending, failed;
            Account() : required(0), covered(0), latest(0) {}
        };
        typedef std::map<Id, Account> Accounts;
        Accounts accounts_;
        Ticket serial_;
        bool exhausted_;
        Ticket Next()
        {
            if (serial_ == ~Ticket(0)) { exhausted_ = true; return 0; }
            return ++serial_;
        }
        Directory(const Directory&);
        Directory& operator=(const Directory&);
    public:
        Directory() : serial_(0), exhausted_(false) {}
        void Reserve(Id user)
        {
            if (!user) return;
            Account& account = accounts_[user];
            account.required = Next();
        }
        Ticket Queue(Id user, Id character, bool storage)
        {
            if (!user || !character || exhausted_) return 0;
            Account& account = accounts_[user];
            if (!account.required) account.required = Next();
            const Ticket ticket = Next();
            if (!ticket) return 0;
            Snapshot snapshot;
            snapshot.character = character;
            snapshot.revision = account.required;
            snapshot.storage = storage;
            account.pending[ticket] = snapshot;
            account.latest = ticket;
            return ticket;
        }
        bool Start(Id user, Ticket ticket)
        {
            Accounts::iterator account = accounts_.find(user);
            if (account == accounts_.end()) return false;
            std::map<Ticket, Snapshot>::iterator job = account->second.pending.find(ticket);
            if (job == account->second.pending.end() || job->second.started) return false;
            // An OLD retry must never physically overwrite a newer snapshot.
            if (job->second.retry && (ticket != account->second.latest ||
                job->second.revision != account->second.required))
            {
                account->second.failed[ticket] = job->second;
                account->second.pending.erase(job);
                return false;
            }
            job->second.started = true;
            return true;
        }
        bool Complete(Id user, Ticket ticket, bool success)
        {
            Accounts::iterator found = accounts_.find(user);
            if (found == accounts_.end()) return false;
            Account& account = found->second;
            std::map<Ticket, Snapshot>::iterator job = account.pending.find(ticket);
            if (job == account.pending.end() || !job->second.started) return false;
            const Snapshot snapshot = job->second;
            account.pending.erase(job);
            if (!success)
            {
                std::map<Ticket, Snapshot>::iterator failed = account.failed.begin();
                while (failed != account.failed.end())
                {
                    std::map<Ticket, Snapshot>::iterator current = failed++;
                    if (current->first < ticket &&
                        current->second.character == snapshot.character &&
                        (snapshot.storage || !current->second.storage))
                        account.failed.erase(current);
                }
                account.failed[ticket] = snapshot;
            }
            else
            {
                // A newer complete snapshot can supersede an older failed
                // snapshot only for the SAME character and storage coverage.
                std::map<Ticket, Snapshot>::iterator failed = account.failed.begin();
                while (failed != account.failed.end())
                {
                    std::map<Ticket, Snapshot>::iterator current = failed++;
                    if (current->first <= ticket &&
                        current->second.character == snapshot.character &&
                        (snapshot.storage || !current->second.storage))
                        account.failed.erase(current);
                }
                if (snapshot.revision > account.covered)
                    account.covered = snapshot.revision;
            }
            return true;
        }
        bool BeginRetry(Id user, Ticket ticket)
        {
            Accounts::iterator found = accounts_.find(user);
            if (found == accounts_.end() || exhausted_) return false;
            Account& account = found->second;
            std::map<Ticket, Snapshot>::iterator failed = account.failed.find(ticket);
            if (failed == account.failed.end() || !account.pending.empty() ||
                ticket != account.latest || failed->second.revision != account.required)
                return false;
            Snapshot snapshot = failed->second;
            snapshot.retry = true;
            snapshot.started = false;
            account.pending[ticket] = snapshot;
            return true;
        }
        bool Failed(Id user, Ticket ticket) const
        {
            Accounts::const_iterator account = accounts_.find(user);
            return account != accounts_.end() &&
                account->second.failed.find(ticket) != account->second.failed.end();
        }
        bool Blocked(Id user) const
        {
            if (exhausted_) return true;
            Accounts::const_iterator found = accounts_.find(user);
            if (found == accounts_.end()) return false;
            const Account& account = found->second;
            return !account.required || account.covered != account.required ||
                !account.pending.empty() || !account.failed.empty();
        }
        void Retire(Id user)
        {
            // Retain the global serial so an old callback cannot match a new
            // account lifecycle, even after its successful state is discarded.
            if (!Blocked(user)) accounts_.erase(user);
        }
    };
}
