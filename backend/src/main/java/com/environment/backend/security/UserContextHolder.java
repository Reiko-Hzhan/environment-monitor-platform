package com.environment.backend.security;

/**
 * 用户上下文持有者
 * 通过 ThreadLocal 存储当前请求的用户ID，实现线程安全的数据传递
 */
public class UserContextHolder {
    private static final ThreadLocal<Long> currentUser = new ThreadLocal<>();

    /**
     * 设置当前用户ID
     * @param userId 用户ID
     */
    public static void setUserId(Long userId) {
        currentUser.set(userId);
    }

    /**
     * 获取当前用户ID
     * @return 用户ID，如果未登录或未设置则返回null
     */
    public static Long getUserId() {
        return currentUser.get();
    }

    /**
     * 清除当前线程的用户ID（通常在请求结束时调用）
     */
    public static void clear() {
        currentUser.remove();
    }
}