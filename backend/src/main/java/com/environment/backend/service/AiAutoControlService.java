package com.environment.backend.service;

import com.environment.backend.dto.response.AiAutoControlResponse;

public interface AiAutoControlService {

    /**
     * 生成AI建议，并在满足条件时自动执行执行器命令
     */
    AiAutoControlResponse generateAndExecute(String deviceId, Long userId);
}
