package com.environment.backend.controller;

import com.environment.backend.dto.request.ThresholdRuleBatchSaveRequest;
import com.environment.backend.dto.response.Result;
import com.environment.backend.dto.response.ThresholdRuleResponse;
import com.environment.backend.service.ThresholdRuleService;
import com.environment.backend.util.UserContextHolder;
import jakarta.validation.Valid;
import lombok.RequiredArgsConstructor;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.PathVariable;
import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.RequestBody;
import org.springframework.web.bind.annotation.RequestMapping;
import org.springframework.web.bind.annotation.RestController;

import java.util.List;

@RestController
@RequestMapping("/api/threshold-rule")
@RequiredArgsConstructor
public class ThresholdRuleController {

    private final ThresholdRuleService thresholdRuleService;

    @GetMapping("/{deviceId}")
    public Result<List<ThresholdRuleResponse>> listRules(@PathVariable String deviceId) {
        Long userId = UserContextHolder.getUserId();
        return Result.success(thresholdRuleService.listByDeviceId(deviceId, userId));
    }

    /**
     * 覆盖保存设备阈值规则，便于前端一次性提交完整配置。
     */
    @PostMapping("/{deviceId}")
    public Result<List<ThresholdRuleResponse>> replaceRules(@PathVariable String deviceId,
                                                            @Valid @RequestBody ThresholdRuleBatchSaveRequest request) {
        Long userId = UserContextHolder.getUserId();
        return Result.success(thresholdRuleService.replaceRules(deviceId, request.getRules(), userId));
    }
}

