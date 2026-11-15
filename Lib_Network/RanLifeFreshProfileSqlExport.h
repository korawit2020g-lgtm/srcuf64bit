#ifndef RANLIFE_FRESH_PROFILE_SQL_EXPORT_H
#define RANLIFE_FRESH_PROFILE_SQL_EXPORT_H

// Local maintenance export only. Uses loaded starter data, never a DB connection.
bool RanLifeExportFreshProfilesSql(const char* path);

#endif
