export module common.logger;
export namespace common::logger {
    void init();
    void draw(bool& open);
    void update_logger_level();
    void destroy();
}
