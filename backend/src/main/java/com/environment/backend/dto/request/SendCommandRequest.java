package com.environment.backend.dto.request;

import lombok.Data;
import jakarta.validation.constraints.NotBlank;

@Data
public class SendCommandRequest {
    @NotBlank
    private String deviceId;
    @NotBlank
    private String commandType;
    private String commandValue;
    /**
     * 命令来源：manual / ai / rule
     */
    private String source;
    /**
     * AI建议ID，可选
     */
    private Long adviceId;

    /**
     * 目标板卡：control/display/collector，默认control
     */
    private String targetBoard;
}