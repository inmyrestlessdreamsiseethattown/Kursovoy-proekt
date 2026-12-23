#ifndef STATISTICS_H
#define STATISTICS_H

#define STATS_START_INDEX 16
#define STATS_END_INDEX 27

typedef struct
{
    int found;
    double min_value;
    int min_index;
    double max_value;
    int max_index;
} StatsResult;

StatsResult compute_statistics(const double* q_values, int count);
void print_statistics(StatsResult result);

#endif