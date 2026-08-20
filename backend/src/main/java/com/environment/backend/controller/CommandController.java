package com.environment.backend.controller;

import com.environment.backend.dto.request.SendCommandRequest;
import com.environment.backend.entity.Command;
import com.environment.backend.dto.response.Result;
import com.environment.backend.service.CommandService;
import com.environment.backend.util.UserContextHolder;
import lombok.RequiredArgsConstructor;
import org.springframework.web.bind.annotation.*;

import jakarta.validation.Valid;
import java.util.List;

@RestController
@RequestMapping("/api/command")
@RequiredArgsConstructor
public class CommandController {

    private final CommandService commandService;

    @PostMapping("/send")
    public Result<?> sendCommand(@Valid @RequestBody SendCommandRequest request) {
        Long userId = UserContextHolder.getUserId();
        commandService.sendCommand(request, userId);
        return Result.success();
    }

    @GetMapping("/list")
    public Result<List<Command>> listCommands(@RequestParam(required = false) String deviceId,
                                              @RequestParam(defaultValue = "20") int limit) {
        Long userId = UserContextHolder.getUserId();
        List<Command> list = commandService.getUserCommands(userId, deviceId, limit);
        return Result.success(list);
    }
}