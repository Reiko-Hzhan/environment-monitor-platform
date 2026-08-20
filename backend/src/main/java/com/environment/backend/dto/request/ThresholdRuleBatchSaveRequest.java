package com.environment.backend.dto.request;

import jakarta.validation.Valid;
import jakarta.validation.constraints.NotNull;
import lombok.Data;

import java.util.List;

@Data
public class ThresholdRuleBatchSaveRequest {

    @NotNull
    private List<@Valid ThresholdRuleItemRequest> rules;
}

