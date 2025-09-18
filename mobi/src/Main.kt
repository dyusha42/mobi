import kotlin.random.Random

open class Human(
    val name: String,
    initialAge: Int,
    speed: Double
) {
    var age: Int = initialAge
        set(value) {
            field = if (value >= 0) value else run {
                println("Ошибка: возраст не может быть отрицательным!")
                field
            }
        }

    var currentSpeed: Double = speed
        set(value) {
            field = if (value >= 0) value else run {
                println("Ошибка: скорость не может быть отрицательной!")
                field
            }
        }

    private var posX = 0.0
    private var posY = 0.0

    open fun move() {
        posX += Random.nextDouble(-currentSpeed, currentSpeed)
        posY += Random.nextDouble(-currentSpeed, currentSpeed)
        println("$name, $age лет -> позиция: (${String.format("%.1f", posX)}, ${String.format("%.1f", posY)})")
    }
}

class Driver(
    name: String,
    age: Int,
    speed: Double,
    private val licenseCategory: String,
    private val carBrand: String
) : Human(name, age, speed) {

    override fun move() {
        // Прямолинейное движение по X, без Random Y
        val newX = currentSpeed + Random.nextDouble(-1.0, 1.0)
        println("Водитель $name, $age лет, за рулём $carBrand, скорость ${"%.1f".format(newX)}, категория прав: $licenseCategory")
    }
}

fun main() {
    val totalTime = 5
    val participants = listOf(
        Human("Эдуард Кузьмин", 25, 2.5),
        Human("Артур Микаэлян", 28, 2.0),
        Human("Антон Мартынов", 30, 3.0),
        Human("Маша Белова", 22, 1.8),
        Human("Кристина Соколовская", 27, 2.2)
    )

    val driver = Driver("Яна Семакина", 26, 5.0, "B", "Toyota")

    for (t in 1..totalTime) {
        println("---------- шан $t ----------")
        driver.move()
        participants.forEach { it.move() }
        println("-----------------------------\n")
        Thread.sleep(1000)
    }
}