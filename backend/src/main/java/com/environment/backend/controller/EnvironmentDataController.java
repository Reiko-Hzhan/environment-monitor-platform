package com.environment.backend.controller;

import com.environment.backend.dto.response.EnvironmentDashboardResponse;
import com.environment.backend.dto.response.Result;
import com.environment.backend.entity.EnvironmentData;
import com.environment.backend.service.EnvironmentDataService;
import com.environment.backend.util.UserContextHolder;
import lombok.RequiredArgsConstructor;
import org.springframework.web.bind.annotation.*;

import java.util.List;

@RestController
@RequestMapping("/api/environment")
@RequiredArgsConstructor
public class EnvironmentDataController {

    private final EnvironmentDataService dataService;

    @GetMapping("/recent/{deviceId}")
    public Result<List<EnvironmentData>> getRecentData(@PathVariable String deviceId,
                                                       @RequestParam(defaultValue = "20") int limit) {
        // 权限校验可在此进行：确保当前用户拥有该设备
        List<EnvironmentData> list = dataService.getRecentByDeviceId(deviceId, limit);
        return Result.success(list);
    }

    @GetMapping("/dashboard/{deviceId}")
    public Result<EnvironmentDashboardResponse> getDashboard(@PathVariable String deviceId,
                                                             @RequestParam(defaultValue = "24h") String range) {
        Long userId = UserContextHolder.getUserId();
        EnvironmentDashboardResponse dashboard = dataService.getDeviceDashboard(deviceId, userId, range);
        return Result.success(dashboard);
    }
}