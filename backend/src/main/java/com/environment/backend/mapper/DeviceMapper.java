package com.environment.backend.mapper;

import com.baomidou.mybatisplus.core.mapper.BaseMapper;
import com.environment.backend.entity.Device;
import com.environment.backend.entity.User;
import org.apache.ibatis.annotations.Mapper;

@Mapper
public interface DeviceMapper extends BaseMapper<Device>{
}
