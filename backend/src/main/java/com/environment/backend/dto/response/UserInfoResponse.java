package com.environment.backend.dto.response;

import lombok.Data;
import java.util.Date;

@Data
public class UserInfoResponse {
    private Long id;
    private String username;
    private String nickname;
    private String email;
    private String phone;
    private Date createTime;
}