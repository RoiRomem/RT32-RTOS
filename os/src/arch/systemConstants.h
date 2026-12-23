#pragma once

static constexpr unsigned int GLOBAL_MEMPOOL_BLOCK_SIZE = 64;
static constexpr unsigned int GLOBAL_MEMPOOL_BLOCK_COUNT = 16;
static constexpr unsigned int GLOBAL_MEMPOOL_STORAGE_SIZE = GLOBAL_MEMPOOL_BLOCK_SIZE * GLOBAL_MEMPOOL_BLOCK_COUNT;

static constexpr unsigned int TASK_MEMPOOL_BLOCK_SIZE = 32;
static constexpr unsigned int TASK_MEMPOOL_BLOCK_COUNT = 4;
static constexpr unsigned int TASK_MEMPOOL_STORAGE_SIZE = TASK_MEMPOOL_BLOCK_SIZE * TASK_MEMPOOL_BLOCK_COUNT;

