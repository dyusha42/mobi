import kotlin.random.Random

open class Human(
    val name: String,
    initialAge: Int,
    speed: Double
) : Runnable {
    var age: Int = initialAge
        set(value) {
            field = if (value >= 0) value else field
        }

    var currentSpeed: Double = speed
        set(value) {
            field = if (value >= 0) value else field
        }

    private var posX = 0.0
    private var posY = 0.0

    override fun run() {
        repeat(5) {
            move()
            Thread.sleep(1000)
        }
    }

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
    private var posX = 0.0

    override fun move() {
        posX += currentSpeed
        println("Водитель $name, $age лет, за рулём $carBrand, позиция X=${"%.1f".format(posX)}, категория: $licenseCategory")
    }
}

fun main() {
    val humans = listOf(
        Human("Эдуард Кузьмин", 25, 2.5),
        Human("Артур Микаэлян", 28, 2.0),
        Human("Антон Мартынов", 30, 3.0)
    )

    val driver = Driver("Яна Семакина", 26, 5.0, "B", "Toyota")

    val threads = humans.map { Thread(it) } + Thread(driver)

    threads.forEach { it.start() }
    threads.forEach { it.join() }
}
