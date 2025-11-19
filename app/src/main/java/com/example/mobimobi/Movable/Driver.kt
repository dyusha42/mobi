import kotlin.random.Random

class Driver(
    name: String,
    age: Int,
    override var speed: Double,
    private val licenseCategory: String,
    private val carBrand: String
) : Human(name, age, speed) {

    override fun move() {
        x += speed + Random.nextDouble(-1.0, 1.0)
        println("водитель $name, $age лет, за рулём $carBrand, скорость ${"%.1f".format(x)}, категория прав: $licenseCategory")
    }
}
