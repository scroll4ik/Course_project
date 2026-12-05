#pragma once

namespace core {

/**
 * @brief Перечисление кодов ошибок.
 * Каждому классу исключений выделен свой диапазон размером 100.
 */
enum class ErrorCode : int {
    // 0–99: AppException (Общие системные ошибки)
    UnknownError = 0,
    SystemFailure = 1,
    NotImplemented = 2,

    // 100–199: FileIOException (Ошибки файлов и целостности данных)
    FileError = 100,
    FileOpenFailed = 101,
    FileReadFailed = 102,
    FileWriteFailed = 103,
    FileCorrupted = 104,
    InvalidFileHeader = 105,
    BrokenReference = 106,

    // 200–299: ValidationException (Ошибки валидации ввода)
    ValidationError = 200,
    EmptyValue = 201,
    NonPositiveValue = 202,
    InvalidDateFormat = 203,
    InvalidCapacity = 204,
    ValueOutOfRange = 205,

    // 300–399: EntityNotFoundException (Поиск сущностей)
    EntityNotFound = 300,
    TrainNotFound = 301,
    TripNotFound = 302,
    StationNotFound = 303,
    UserNotFound = 304,
    TicketNotFound = 305,
    ParcelNotFound = 306,

    // 400–499: AuthException (Авторизация и права доступа)
    AuthError = 400,
    InvalidCredentials = 401,
    LoginAlreadyExists = 402,
    AccessDenied = 403,
    NotAuthenticated = 404,

    // 500–599: BookingException (Билеты и посылки)
    BookingError = 500,
    NoSeatsAvailable = 501,
    SeatAlreadyTaken = 502,
    TripAlreadyDeparted = 503,
    ReturnDeadlinePassed = 504,
    ParcelWeightExceeded = 505,
    CargoCapacityExceeded = 506,
    WrongTrainServiceType = 507,
    AlreadyCancelled = 508,

    // 600–699: RouteNotFoundException (Маршрутизация и граф)
    RouteNotFound = 600,
    NoDirectRoute = 601,
    NoCompositeRoute = 602,
    SameOriginAndDestination = 603,
    DisconnectedStations = 604,

    // 700–799: UndoException (Механизм отмены действий)
    UndoError = 700,
    UndoHistoryEmpty = 701,
    CommandRollbackFailed = 702,

    // 800–899: ContainerException (Собственные контейнеры Ring и Graph)
    ContainerError = 800,
    ContainerEmpty = 801,
    IndexOutOfBounds = 802,
    DuplicateVertex = 803,
    VertexNotFound = 804
};

} // namespace core