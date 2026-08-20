package com.environment.backend.dto.request;

import jakarta.validation.constraints.DecimalMin;
import jakarta.validation.constraints.NotBlank;
import jakarta.validation.constraints.NotNull;
import lombok.Data;

import java.math.BigDecimal;

@Data
public class ThresholdRuleItemRequest {

    @NotBlank
    private String sensorKey;

    /**
     * 支持: gt/gte/lt/lte 或 >/>=/</<=
     */
    @NotBlank
    private String operator;

    @NotNull
    @DecimalMin(value = "0", inclusive = false)
    private BigDecimal thresholdValue;

    @NotBlank
    private String commandType;

    private String commandValue;

    /**
     * control/display/collector，默认 control
     */
    private String targetBoard;

    /**
     * true 启用，false 禁用；默认 true
     */
    private Boolean enabled;

    /**
     * 触发冷却时间，单位秒，默认 0
     */
    private Integer cooldownSeconds;
}

