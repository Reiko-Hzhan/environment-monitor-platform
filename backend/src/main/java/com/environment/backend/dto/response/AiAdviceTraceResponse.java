package com.environment.backend.dto.response;

import com.environment.backend.entity.AiAdvice;
import com.environment.backend.entity.Command;
import lombok.Data;

import java.util.List;

@Data
public class AiAdviceTraceResponse {
    private AiAdvice advice;
    private List<Command> commands;
}

