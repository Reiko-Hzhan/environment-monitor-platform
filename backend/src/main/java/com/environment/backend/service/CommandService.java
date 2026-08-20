package com.environment.backend.service;

import com.environment.backend.dto.request.SendCommandRequest;
import com.environment.backend.entity.Command;
import java.util.List;

public interface CommandService {
    void sendCommand(SendCommandRequest request, Long userId);
    void handleCommandAck(String deviceId, String payload);
    List<Command> getUserCommands(Long userId, String deviceId, int limit);
    List<Command> getCommandsByAdviceId(Long userId, Long adviceId);
}