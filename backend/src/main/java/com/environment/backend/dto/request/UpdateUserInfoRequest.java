package com.environment.backend.dto.request;

import lombok.Data;

@Data
public class UpdateUserInfoRequest {
    private String nickname;   // 昵称（可选）
    private String email;      // 邮箱（可选）
    private String phone;      // 手机号（可选）
}