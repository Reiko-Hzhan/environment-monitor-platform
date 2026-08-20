package com.environment.backend.mapper;

import com.baomidou.mybatisplus.core.mapper.BaseMapper;
import com.environment.backend.entity.AiAdvice;
import com.environment.backend.entity.Command;
import org.apache.ibatis.annotations.Mapper;

@Mapper
public interface AiAdviceMapper extends BaseMapper<AiAdvice> {
}
