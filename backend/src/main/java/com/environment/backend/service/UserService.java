package com.environment.backend.service;

import com.environment.backend.dto.request.LoginRequest;
import com.environment.backend.dto.request.RegisterRequest;
import com.environment.backend.dto.request.UpdateUserInfoRequest;
import com.environment.backend.entity.User;

public interface UserService {
    void register(RegisterRequest request);
    String login(LoginRequest request);
    User getCurrentUser();                 // 从上下文获取当前用户
    User getUserById(Long userId);         // 根据 ID 查询用户
    void updateUserInfo(Long userId, UpdateUserInfoRequest request);
}