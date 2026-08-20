package com.environment.backend.controller;

import com.environment.backend.dto.response.AiAdviceTraceResponse;
import com.environment.backend.dto.response.Result;
import com.environment.backend.entity.AiAdvice;
import com.environment.backend.entity.Command;
import com.environment.backend.service.AiAdviceService;
import com.environment.backend.service.CommandService;
import com.environment.backend.util.UserContextHolder;
import lombok.RequiredArgsConstructor;
import org.springframework.web.bind.annotation.*;

import java.util.List;

@RestController
@RequestMapping("/api/advice")
@RequiredArgsConstructor
public class AiAdviceController {

    private final AiAdviceService adviceService;
    private final CommandService commandService;

    @GetMapping("/list")
    public Result<List<AiAdvice>> listAdvices(@RequestParam(required = false) String deviceId) {
        Long userId = UserContextHolder.getUserId();
        List<AiAdvice> list = adviceService.getUserAdvices(userId, deviceId);
        return Result.success(list);
    }

    @PostMapping("/generate")
    public Result<String> generateAdvice(@RequestParam String deviceId) {
        Long userId = UserContextHolder.getUserId();
        String advice = adviceService.generateAdviceForDevice(deviceId, userId);
        return Result.success(advice);
    }

    @GetMapping("/trace/{adviceId}")
    public Result<AiAdviceTraceResponse> getAdviceTrace(@PathVariable Long adviceId) {
        Long userId = UserContextHolder.getUserId();
        AiAdvice advice = adviceService.getUserAdviceById(userId, adviceId);
        if (advice == null) {
            return Result.error("AI建议不存在或无权限");
        }

        List<Command> commands = commandService.getCommandsByAdviceId(userId, adviceId);

        AiAdviceTraceResponse response = new AiAdviceTraceResponse();
        response.setAdvice(advice);
        response.setCommands(commands);
        return Result.success(response);
    }
}