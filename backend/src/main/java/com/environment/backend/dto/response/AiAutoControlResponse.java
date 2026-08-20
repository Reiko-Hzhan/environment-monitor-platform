package com.environment.backend.dto.response;

import lombok.Data;

@Data
public class AiAutoControlResponse {
    /**
     * AI生成的建议文本
     */
    private String advice;

    /**
     * 是否自动执行了控制命令
     */
    private Boolean autoExecuted;

    /**
     * 执行器类型，比如 fan / pump / light
     */
    private String commandType;

    /**
     * 执行器参数值，比如 ON / OFF / 80
     */
    private String commandValue;

    /**
     * AI置信度，建议 0~1
     */
    private Double confidence;

    /**
     * 结果说明
     */
    private String message;
}
