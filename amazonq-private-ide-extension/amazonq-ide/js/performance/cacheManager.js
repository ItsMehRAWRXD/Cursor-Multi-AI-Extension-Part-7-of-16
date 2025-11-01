class CacheManager {
    constructor() {
        this.memoryCache = new Map();
        this.cacheStats = { hits: 0, misses: 0 };
    }

    set(key, value, ttl = 3600000) {
        this.memoryCache.set(key, { value, expiresAt: Date.now() + ttl });
    }

    get(key) {
        const cached = this.memoryCache.get(key);
        if (!cached || Date.now() > cached.expiresAt) {
            this.cacheStats.misses++;
            return null;
        }
        this.cacheStats.hits++;
        return cached.value;
    }

    clear() {
        this.memoryCache.clear();
        this.cacheStats = { hits: 0, misses: 0 };
    }

    getStats() {
        const total = this.cacheStats.hits + this.cacheStats.misses;
        return {
            size: this.memoryCache.size,
            hits: this.cacheStats.hits,
            misses: this.cacheStats.misses,
            hitRate: total > 0 ? (this.cacheStats.hits / total * 100).toFixed(2) : 0
        };
    }

    cleanup() {
        const now = Date.now();
        for (const [key, cached] of this.memoryCache.entries()) {
            if (now > cached.expiresAt) this.memoryCache.delete(key);
        }
    }
}

if (typeof module !== 'undefined' && module.exports) {
    module.exports = CacheManager;
}
