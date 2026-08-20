package com.environment.backend.controller;

import com.environment.backend.dto.request.LoginRequest;
import com.environment.backend.dto.request.RegisterRequest;
import com.environment.backend.dto.request.UpdateUserInfoRequest;
import com.environment.backend.dto.response.Result;
import com.environment.backend.dto.response.UserInfoResponse;
import com.environment.backend.entity.User;
import com.environment.backend.service.UserService;
import com.environment.backend.util.UserContextHolder;
import lombok.RequiredArgsConstructor;
import org.springframework.web.bind.annotation.*;

import jakarta.validation.Valid;

@RestController
@RequestMapping("/api/user")
@RequiredArgsConstructor
public class UserController {

    private final UserService userService;

    @PostMapping("/register")
    public Result<?> register(@Valid @RequestBody RegisterRequest request) {
        userService.register(request);
        return Result.success();
    }

    @PostMapping("/login")
    public Result<String> login(@Valid @RequestBody LoginRequest request) {
        String token = userService.login(request);
        return Result.success(token);
    }

    /**
     * 获取当前登录用户的详细信息
     */
    @GetMapping("/info")
    public Result<UserInfoResponse> getUserInfo() {
        Long userId = UserContextHolder.getUserId();
        User user = userService.getUserById(userId);
        if (user == null) {
            return Result.error("用户不存在");
        }
        UserInfoResponse response = new UserInfoResponse();
        response.setId(user.getId());
        response.setUsername(user.getUsername());
        response.setNickname(user.getNickname());
        response.setEmail(user.getEmail());
        response.setPhone(user.getPhone());
        response.setCreateTime(user.getCreateTime());
        return Result.success(response);
    }

    /**
     * 修改当前用户信息（仅允许修改 nickname, email, phone）
     */
    @PutMapping("/update")
    public Result<?> updateUserInfo(@Valid @RequestBody UpdateUserInfoRequest request) {
        Long userId = UserContextHolder.getUserId();
        userService.updateUserInfo(userId, request);
        return Result.success();
    }
}