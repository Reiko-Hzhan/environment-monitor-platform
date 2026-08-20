package com.environment.backend.controller;

import com.environment.backend.dto.response.AiAutoControlResponse;
import com.environment.backend.dto.response.Result;
import com.environment.backend.service.AiAutoControlService;
import com.environment.backend.util.UserContextHolder;
import lombok.RequiredArgsConstructor;
import org.springframework.web.bind.annotation.*;

@RestController
@RequestMapping("/api/ai-control")
@RequiredArgsConstructor
public class AiAutoControlController {

    private final AiAutoControlService aiAutoControlService;

    /**
     * AI生成建议，并在满足条件时自动执行执行器
     */
    @PostMapping("/execute/{deviceId}")
    public Result<AiAutoControlResponse> generateAndExecute(@PathVariable String deviceId) {
        Long userId = UserContextHolder.getUserId();
        AiAutoControlResponse response = aiAutoControlService.generateAndExecute(deviceId, userId);
        return Result.success(response);
    }
}
