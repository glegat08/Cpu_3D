#pragma once

#include "Rendering/ThreadPool.h"
#include <algorithm>

namespace TerrainTasks
{
    // The caller owns the pool until this synchronous batch is finished.
    template <typename Function>
    void For(int count, ThreadPool* pool, const Function& function)
    {
        constexpr int batchSize = 256;
        const auto batch = [&](int index, int)
        {
            const int end = std::min((index + 1) * batchSize, count);
            for (int i = index * batchSize; i < end; ++i)
                function(i);
        };
        const int batches = (count + batchSize - 1) / batchSize;
        if (pool)
            pool->ParallelFor(batches, batch);
        else
        {
            for (int i = 0; i < batches; ++i)
                batch(i, 0);
        }
    }
}
